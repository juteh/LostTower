"""Exportiert die Graybox einer Map als Tools/Terrain/graybox_<Map>.json (Editor-Python, M5b Task 4).

Quelle für jeden späteren Generator-Lauf: Layout-Änderungen werden in der JSON eingetragen,
nachdem die Graybox-Blöcke durch das Landscape ersetzt wurden.
"""
import json
import os

import unreal

import terrain_core as tc
import terrain_verify as tv

HERE = os.path.dirname(os.path.abspath(__file__))
BIOME = {"L_Bay": "bay", "L_Jungle": "jungle", "L_Mountain": "mountain"}


def json_path(map_name):
    return os.path.join(HERE, "graybox_%s.json" % map_name)


def _box_of(actor):
    comp = actor.static_mesh_component
    bb = comp.static_mesh.get_bounding_box()
    lc = (bb.min + bb.max) * 0.5
    he = (bb.max - bb.min) * 0.5
    xf = comp.get_world_transform()
    c = xf.transform_location(lc)
    s = xf.scale3d
    r = xf.rotation.rotator()
    label = actor.get_actor_label()
    return dict(name=label, kind=tc.classify(label), center=(c.x, c.y, c.z),
                half=(abs(he.x * s.x), abs(he.y * s.y), abs(he.z * s.z)), rot=(r.pitch, r.yaw, r.roll))


def _ground_top(boxes, x, y, z):
    tops = [t for b in boxes if b["kind"] in ("ground", "path", "sea")
            for t in [tc.top_z(b, x, y)] if t is not None and t <= z + 100.0]
    return max(tops) if tops else None


def export_map(map_name):
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    les.load_level("/Game/LostTower/Maps/" + map_name)
    world = unreal.EditorLevelLibrary.get_editor_world()
    actors = unreal.GameplayStatics.get_all_actors_of_class(world, unreal.StaticMeshActor)
    boxes = [_box_of(a) for a in actors]
    anchors = []
    for a in tv.anchor_actors(world):
        loc = a.get_actor_location()
        top = _ground_top(boxes, loc.x, loc.y, loc.z)
        anchors.append(dict(name=tv._label(a), cls=a.get_class().get_name(), x=loc.x, y=loc.y, z=loc.z,
                            ground_offset=None if top is None else loc.z - top, lock_r=400.0))
    sea = [b for b in boxes if b["kind"] == "sea"]
    water_z = max(b["center"][2] + b["half"][2] for b in sea) if sea else None
    data = dict(map=map_name, biome=BIOME[map_name], water_z=water_z, boxes=boxes, anchors=anchors,
                baseline=dict(paths=tv.path_report(world)))
    with open(json_path(map_name), "w", encoding="utf-8") as f:
        json.dump(data, f, indent=1)
    return json_path(map_name)


def load(map_name):
    with open(json_path(map_name), encoding="utf-8") as f:
        return json.load(f)
