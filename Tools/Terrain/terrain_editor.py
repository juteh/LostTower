"""Baut aus graybox_<Map>.json das Landscape einer Map (Editor-Python, M5b Task 5/7).

    build_map("L_Bay")

Schreibt nur die Edit-Layer "Generated". "Manual" (darüber) gehört dem Nutzer und wird nie geschrieben.
Spielstellen werden nur in Z auf das fertige Gelände (inkl. Manual) gesetzt.
"""
import unreal

import graybox_export as gx
import terrain_core as tc

ROOT = "/Game/LostTower/World/Landscape"
GENERATED = "Generated"
MANUAL = "Manual"
REMOVE_KINDS = ("ground", "path", "wall", "sea")
INVISIBLE_KINDS = ("bound",)
BOUNDS_FOLDER = "Bounds"


def _label(map_name):
    return "Terrain_" + map_name


def find_landscape(world, map_name):
    for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Landscape):
        if a.get_actor_label() == _label(map_name):
            return a
    return None


def _landscape_frame(world, map_name):
    """Rahmen (origin, nx, ny) des vorhandenen Landscapes, sonst None. Ein erneuter Lauf rastert in diesen
    Rahmen, damit Layout-Änderungen in der JSON das Landscape (und die Ebene Manual) nicht ersetzen."""
    land = find_landscape(world, map_name)
    if land is None:
        return None
    res = unreal.get_editor_subsystem(unreal.LandscapeEditorSubsystem).get_landscape_resolution(land)
    loc = land.get_actor_location()
    return dict(origin=(loc.x, loc.y), nx=res.x, ny=res.y)


def _ensure_landscape(world, map_name, grid):
    les = unreal.get_editor_subsystem(unreal.LandscapeEditorSubsystem)
    land = find_landscape(world, map_name)
    comps = ((grid["nx"] - 1) // 63, (grid["ny"] - 1) // 63)
    if land is None:
        # create_landscape erwartet die Mitte; der Actor liegt danach an der Min-Ecke (= Grid-Ursprung).
        cx = grid["origin"][0] + (grid["nx"] - 1) * grid["cell"] / 2.0
        cy = grid["origin"][1] + (grid["ny"] - 1) * grid["cell"] / 2.0
        land = les.create_landscape(unreal.Vector(cx, cy, 0.0), unreal.Rotator(0, 0, 0),
                                    unreal.Vector(100.0, 100.0, 100.0), unreal.IntPoint(*comps), 1, 63,
                                    unreal.load_asset(ROOT + "/M_Landscape_Island"))
        land.set_actor_label(_label(map_name))
    res = les.get_landscape_resolution(land)
    loc = land.get_actor_location()
    if abs(loc.x - grid["origin"][0]) > 1 or abs(loc.y - grid["origin"][1]) > 1:
        raise RuntimeError("Landscape %s liegt bei %.0f/%.0f statt %.0f/%.0f" % (_label(map_name), loc.x, loc.y, *grid["origin"]))
    if (res.x, res.y) != (grid["nx"], grid["ny"]):
        raise RuntimeError("Landscape %s hat %dx%d statt %dx%d – Rahmen passt nicht zum Grid."
                           % (_label(map_name), res.x, res.y, grid["nx"], grid["ny"]))
    _ensure_edit_layers(land)
    for layer in tc.LAYERS:
        info = unreal.load_asset("%s/LayerInfo/%s_LayerInfo" % (ROOT, layer))
        if layer in [str(n) for n in land.get_target_layer_names()]:
            land.set_target_layer_info(layer, info)
        else:
            land.add_target_layer(layer, info)
    return land


def _ensure_edit_layers(land):
    """Unterste Ebene heißt Generated (neue Landscapes: die Standard-Ebene wird umbenannt), Manual liegt darüber."""
    layers = list(land.get_edit_layers())
    names = [str(l.get_layer_name()) for l in layers]
    if GENERATED not in names:
        layers[0].set_layer_name(GENERATED)
    if MANUAL not in names:
        land.create_edit_layer(MANUAL)
    names = [str(l.get_layer_name()) for l in land.get_edit_layers()]
    if names.index(GENERATED) > names.index(MANUAL):
        raise RuntimeError("Edit-Layer-Reihenfolge falsch: %s" % names)


def _replace_graybox(world, data, low):
    by_label = {a.get_actor_label(): a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.StaticMeshActor)}
    removed, hidden = [], []
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for b in data["boxes"]:
        actor = by_label.get(b["name"])
        if actor is None:
            continue
        if b["kind"] in INVISIBLE_KINDS or b["name"] in low:
            actor.set_actor_hidden_in_game(True)
            actor.static_mesh_component.set_visibility(False)  # auch im Editor unsichtbar, Kollision bleibt
            actor.static_mesh_component.set_collision_profile_name("InvisibleWall")
            actor.set_folder_path(BOUNDS_FOLDER)
            hidden.append(b["name"])
        elif b["kind"] in REMOVE_KINDS:
            eas.destroy_actor(actor)
            removed.append(b["name"])
    return removed, hidden


def _place_anchors(world, data, land):
    les = unreal.get_editor_subsystem(unreal.LandscapeEditorSubsystem)
    merged = list(les.get_heightmap_data(land, ""))
    res = les.get_landscape_resolution(land)
    origin = land.get_actor_location()
    grid = dict(origin=(origin.x, origin.y), cell=100, nx=res.x, ny=res.y, h=merged)
    by_label = {}
    for a in unreal.EditorLevelLibrary.get_all_level_actors():
        by_label[a.get_actor_label()] = a
    moved = []
    for a in data["anchors"]:
        actor = by_label.get(a["name"])
        if actor is None or a.get("ground_offset") is None:
            continue
        loc = actor.get_actor_location()
        z = tc.sample_height(grid, loc.x, loc.y) + a["ground_offset"]
        if abs(z - loc.z) > 0.5:
            actor.set_actor_location(unreal.Vector(loc.x, loc.y, z), False, True)
            moved.append((a["name"], round(z - loc.z, 1)))
    return moved


OCEAN_LABEL = "Ocean_Bay"


OCEAN_INLAND_CM = 800.0  # Spline-Kante liegt so weit landeinwärts unter dem Sand: Wasserlinie = Schnitt mit dem Gelände


def ensure_ocean(world, data):
    """Meer (Water-Plugin) für Maps mit water_z. Legt Ocean_Bay an, falls es fehlt, und stellt es bei jedem Lauf ein:
    Spline-Rechteck mit Kante OCEAN_INLAND_CM landseitig des Ufers; Standard-Ozeanwellen bleiben (flaches Wasser dämpft sie am Ufer)."""
    if data.get("water_z") is None:
        return None
    ocean = None
    for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.WaterBodyOcean):
        if a.get_actor_label() == OCEAN_LABEL:
            ocean = a
    z = data["water_z"]
    if ocean is None:
        eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        ocean = eas.spawn_actor_from_class(unreal.WaterBodyOcean, unreal.Vector(0, 0, z))
        ocean.set_actor_label(OCEAN_LABEL)
    ocean.get_water_body_component().set_editor_property("affects_landscape", False)
    sea = [b for b in data["boxes"] if b["kind"] == "sea"]
    edge_x = max(b["center"][0] + b["half"][0] for b in sea) + OCEAN_INLAND_CM
    sp = ocean.get_water_spline()
    sp.clear_spline_points(False)
    for x, y in ((edge_x, -40000), (40000, -40000), (40000, 60000), (edge_x, 60000)):
        sp.add_spline_point(unreal.Vector(x, y, z), unreal.SplineCoordinateSpace.WORLD, False)
    for i in range(4):
        sp.set_spline_point_type(i, unreal.SplinePointType.LINEAR, False)
    sp.set_closed_loop(True, False)
    sp.update_spline()
    return ocean


def build_map(map_name, seed=1, save=True):
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    world = unreal.EditorLevelLibrary.get_editor_world()
    if world.get_name() != map_name:
        les.load_level("/Game/LostTower/Maps/" + map_name)
        world = unreal.EditorLevelLibrary.get_editor_world()
    data = gx.load(map_name)
    grid, weights, low = tc.generate(data, seed, frame=_landscape_frame(world, map_name))
    land = _ensure_landscape(world, map_name, grid)
    lsub = unreal.get_editor_subsystem(unreal.LandscapeEditorSubsystem)
    lsub.set_heightmap_data(land, GENERATED, grid["h"])
    for layer in tc.LAYERS:
        lsub.set_weightmap_data(land, GENERATED, layer, [v / 255.0 for v in weights[layer]])
    removed, hidden = _replace_graybox(world, data, low)
    moved = _place_anchors(world, data, land)
    ensure_ocean(world, data)
    unreal.SystemLibrary.execute_console_command(world, "RebuildNavigation")
    if save:
        les.save_current_level()
    return dict(landscape=land.get_actor_label(), size=(grid["nx"], grid["ny"]), removed=len(removed),
                hidden=hidden, low_walls=low, moved=moved)
