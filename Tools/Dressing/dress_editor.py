"""Dressing im Editor (M5c). Aufruf im Editor-Python:
import sys; sys.path[:0] = [r'<Projekt>/Tools/Dressing', r'<Projekt>/Tools/Terrain']
import dress_editor; dress_editor.dress_map('L_Bay')

Erneuter Lauf: Quellen, zu denen schon Meshes (Tag LTDress) existieren, bleiben unangetastet – von Hand
verschobene oder gelöschte Meshes kommen also nicht zurück. Alles neu: Ordner "Dressing" löschen und neu laufen lassen.
"""
import unreal

import dress_core as dc
import graybox_export as gx
import terrain_core as tc

TAG = "LTDress"
SRC_PREFIX = "LTDressSrc:"
FOLDER = "Dressing"
COLLIDER_FOLDER = "Colliders"
FOLIAGE_ACTOR = "/Game/Fab/Megascans/Plants/BP_GlobalFoliageActor"
FOLIAGE_TYPES = "/Game/LostTower/Foliage"
FOLIAGE_TAG = "LTDressFoliage"


def _ground_grid(world, map_name):
    import terrain_editor as te
    land = te.find_landscape(world, map_name)
    les = unreal.get_editor_subsystem(unreal.LandscapeEditorSubsystem)
    res = les.get_landscape_resolution(land)
    o = land.get_actor_location()
    return dict(origin=(o.x, o.y), cell=100, nx=res.x, ny=res.y, h=list(les.get_heightmap_data(land, "")))


def _dressed_sources(actors):
    out = set()
    for a in actors:
        tags = [str(t) for t in a.tags]
        if TAG in tags:
            out.update(t[len(SRC_PREFIX):] for t in tags if t.startswith(SRC_PREFIX))
    return out


def _z(grid, it, by_label):
    """Pivot-Höhe: z_abs absolut, z_src relativ zur Mitte der Graybox-Quelle im Level, sonst z_rel übers Gelände."""
    m = dc.MESHES[it["mesh"]]
    if "z_abs" in it:
        base = it["z_abs"]
    elif "z_src" in it:
        base = by_label[it["source"]].get_actor_location().z + it["z_src"]
    else:
        base = tc.sample_height(grid, it["x"], it["y"]) + it["z_rel"]
    return base - m["z_min"] * it["scale"][2]


def _rot(it):
    return unreal.Rotator(roll=it["roll"], pitch=it["pitch"], yaw=it["yaw"])


def _spawn(eas, grid, it, index, by_label):
    mesh = unreal.load_asset(dc.MESHES[it["mesh"]]["path"])
    actor = eas.spawn_actor_from_object(mesh, unreal.Vector(it["x"], it["y"], _z(grid, it, by_label)), _rot(it))
    actor.set_actor_scale3d(unreal.Vector(*it["scale"]))
    actor.set_actor_label("Dress_%s_%02d" % (it["source"], index))
    actor.set_folder_path("%s/%s" % (FOLDER, it["source"].rstrip("0123456789_")))
    actor.tags = [TAG, SRC_PREFIX + it["source"]]
    actor.static_mesh_component.set_collision_profile_name("NoCollision")
    return actor


def _foliage_type(key):
    """FoliageType-Asset je Mesh-Schlüssel (FT_<key>), ohne Kollision; wird bei Bedarf angelegt."""
    path = "%s/FT_%s" % (FOLIAGE_TYPES, key)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    ft = tools.create_asset("FT_" + key, FOLIAGE_TYPES, unreal.FoliageType_InstancedStaticMesh,
                            unreal.FoliageType_InstancedStaticMeshFactory())
    ft.set_editor_property("mesh", unreal.load_asset(dc.MESHES[key]["path"]))
    bi = ft.get_editor_property("body_instance")
    bi.set_editor_property("collision_profile_name", "NoCollision")
    bi.set_editor_property("collision_enabled", unreal.CollisionEnabled.NO_COLLISION)
    ft.set_editor_property("body_instance", bi)
    ft.set_editor_property("enable_density_scaling", True)
    unreal.EditorAssetLibrary.save_loaded_asset(ft)
    return ft


def _plant_foliage(world, grid, items, by_label):
    by_mesh = {}
    for it in items:
        t = unreal.Transform(unreal.Vector(it["x"], it["y"], _z(grid, it, by_label)), _rot(it), unreal.Vector(*it["scale"]))
        by_mesh.setdefault(it["mesh"], []).append(t)
    for key, transforms in sorted(by_mesh.items()):
        unreal.InstancedFoliageActor.add_instances(world, _foliage_type(key), transforms)
    return sum(len(t) for t in by_mesh.values())


def clear_foliage(map_name=None):
    """Entfernt alle Dressing-Foliage (FT_* aus FOLIAGE_TYPES) im offenen Level, damit dress_map neu pflanzt."""
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    for path in unreal.EditorAssetLibrary.list_assets(FOLIAGE_TYPES, recursive=False):
        unreal.InstancedFoliageActor.remove_all_instances(world, unreal.load_asset(path))
    for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
        if isinstance(a, unreal.InstancedFoliageActor):
            a.tags = [t for t in a.tags if str(t) != FOLIAGE_TAG]


def dress_map(map_name, seed=1, save=True):
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    world = ues.get_editor_world()
    if world.get_name() != map_name:
        les.load_level("/Game/LostTower/Maps/" + map_name)
        world = ues.get_editor_world()
    plan = dc.plan_map(gx.load(map_name), seed)
    actors = eas.get_all_level_actors()
    by_label = {a.get_actor_label(): a for a in actors}
    done = _dressed_sources(actors)
    grid = _ground_grid(world, map_name)

    spawned, counter = 0, {}
    for it in plan["items"]:
        if it["source"] in done or it.get("foliage"):
            continue
        k = counter[it["source"]] = counter.get(it["source"], 0) + 1
        _spawn(eas, grid, it, k, by_label)
        spawned += 1
    # Foliage (Dickicht): nur beim ersten Lauf; danach von Hand mit dem Foliage-Werkzeug pflegen.
    foliage = [it for it in plan["items"] if it.get("foliage")]
    planted = 0
    ifas = [a for a in actors if isinstance(a, unreal.InstancedFoliageActor)]
    if foliage and not any(FOLIAGE_TAG in [str(t) for t in a.tags] for a in ifas):
        planted = _plant_foliage(world, grid, foliage, by_label)
        for a in eas.get_all_level_actors():
            if isinstance(a, unreal.InstancedFoliageActor):
                a.tags = list(a.tags) + [FOLIAGE_TAG]
    hidden = []
    for name in plan["hide"]:
        a = by_label.get(name)
        if a is None:
            continue
        a.static_mesh_component.set_visibility(False)
        a.set_actor_hidden_in_game(True)
        a.set_folder_path(COLLIDER_FOLDER)
        hidden.append(name)
    removed = []
    for name in plan["remove"]:
        a = by_label.get(name)
        if a is not None:
            eas.destroy_actor(a)
            removed.append(name)
    if not any(a.get_class().get_name().startswith("BP_GlobalFoliageActor") for a in actors):
        bp = unreal.load_asset(FOLIAGE_ACTOR)
        if bp is not None:
            fa = eas.spawn_actor_from_object(bp, unreal.Vector(0, 0, 0))
            fa.set_folder_path(FOLDER)
    if save:
        les.save_current_level()
    return dict(spawned=spawned, foliage=planted, skipped_sources=len(done), hidden=len(hidden), removed=removed)
