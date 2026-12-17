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


def _spawn(eas, grid, it, index):
    m = dc.MESHES[it["mesh"]]
    sz = it["scale"][2]
    if "z_abs" in it:
        z = it["z_abs"] - m["z_min"] * sz
    else:
        z = tc.sample_height(grid, it["x"], it["y"]) + it["z_rel"] - m["z_min"] * sz
    mesh = unreal.load_asset(m["path"])
    actor = eas.spawn_actor_from_object(mesh, unreal.Vector(it["x"], it["y"], z),
                                        unreal.Rotator(roll=it["roll"], pitch=it["pitch"], yaw=it["yaw"]))
    actor.set_actor_scale3d(unreal.Vector(*it["scale"]))
    actor.set_actor_label("Dress_%s_%02d" % (it["source"], index))
    actor.set_folder_path("%s/%s" % (FOLDER, it["source"].rstrip("0123456789_")))
    actor.tags = [TAG, SRC_PREFIX + it["source"]]
    actor.static_mesh_component.set_collision_profile_name("NoCollision")
    return actor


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
        if it["source"] in done:
            continue
        k = counter[it["source"]] = counter.get(it["source"], 0) + 1
        _spawn(eas, grid, it, k)
        spawned += 1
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
    return dict(spawned=spawned, skipped_sources=len(done), hidden=len(hidden), removed=removed)
