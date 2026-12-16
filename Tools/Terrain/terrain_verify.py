"""Prüfungen für M5b (Editor-Python): Wege, Boden, Abstände, Framerate, Screenshots."""
import math

import unreal

ANCHOR_CLASSES = ("PlayerStart", "LTZoneGate", "LTCampfire", "LTChest", "LTInscription", "LTBattleArena")
SAFE_CM = 1500.0
REACH_CM = 300.0


def _is_enemy(actor):
    return "OverworldEnemy" in actor.get_class().get_name()


def anchor_actors(world):
    out = []
    for name in ANCHOR_CLASSES:
        cls = getattr(unreal, name)
        out += list(unreal.GameplayStatics.get_all_actors_of_class(world, cls))
    out += [a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Pawn) if _is_enemy(a)]
    return out


def _label(actor):
    return actor.get_actor_label() if hasattr(actor, "get_actor_label") else actor.get_name()


def path_report(world, anchors=None):
    """Weglänge (cm) jedes PlayerStart zu jedem anderen Anchor; -1 = unerreichbar."""
    anchors = anchors if anchors is not None else anchor_actors(world)
    starts = [a for a in anchors if isinstance(a, unreal.PlayerStart)]
    out = {}
    for s in starts:
        for t in anchors:
            # Arenen erreicht man per Teleport, nicht zu Fuß.
            if t is s or isinstance(t, (unreal.PlayerStart, unreal.LTBattleArena)):
                continue
            goal = t.get_actor_location()
            # Truhen/Inschriften blockieren das NavMesh an ihrer Stelle: Ziel auf das NavMesh daneben projizieren.
            proj = unreal.NavigationSystemV1.project_point_to_navigation(world, goal, None, None, unreal.Vector(REACH_CM, REACH_CM, 500.0))
            if proj is None:
                out["%s->%s" % (_label(s), _label(t))] = -1.0
                continue
            p = unreal.NavigationSystemV1.find_path_to_location_synchronously(world, s.get_actor_location(), proj)
            pts = p.get_editor_property("path_points") if p is not None else []
            ok = len(pts) > 1 and math.hypot(pts[-1].x - goal.x, pts[-1].y - goal.y) <= REACH_CM
            out["%s->%s" % (_label(s), _label(t))] = round(p.get_path_length(), 1) if ok else -1.0
    return out


def compare_paths(baseline, now, longer=0.15, shorter=0.05):
    """Verstöße gegen das Band [-shorter, +longer] relativ zur Baseline."""
    bad = []
    for k, b in baseline.items():
        n = now.get(k)
        if b <= 0:
            continue
        if n is None or n < 0:
            bad.append("%s: unerreichbar (vorher %.0f)" % (k, b))
        elif n > b * (1 + longer) or n < b * (1 - shorter):
            bad.append("%s: %.0f statt %.0f (%+.0f%%)" % (k, n, b, (n / b - 1) * 100))
    return bad


def safety_report(world):
    """Gegner näher als 15 m an Ankunftspunkt (PlayerStart) oder Lagerfeuer."""
    enemies = [a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Pawn) if _is_enemy(a)]
    safe = list(unreal.GameplayStatics.get_all_actors_of_class(world, unreal.PlayerStart))
    safe += list(unreal.GameplayStatics.get_all_actors_of_class(world, unreal.LTCampfire))
    bad = []
    for e in enemies:
        for s in safe:
            d = e.get_actor_location() - s.get_actor_location()
            d2 = math.hypot(d.x, d.y)
            if d2 < SAFE_CM:
                bad.append("%s <-> %s: %.0f cm" % (_label(e), _label(s), d2))
    return bad


def ground_z(world, x, y, z_from=100000.0, only=None, ignore=()):
    """Höchster Treffer senkrecht nach unten; only = Actor, auf den der Treffer beschränkt wird.
    Andere blockierende Actors davor (Requisiten, auf denen etwas steht) werden übersprungen."""
    ignore = list(ignore)
    for _ in range(8):
        hits = unreal.SystemLibrary.line_trace_multi(world, unreal.Vector(x, y, z_from), unreal.Vector(x, y, -100000.0),
                                                    unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, ignore, unreal.DrawDebugTrace.NONE, True)
        if not hits:
            return None
        for h in hits:
            t = h.to_tuple()
            if only is None or t[9] == only:
                return t[4].z
        ignore += [h.to_tuple()[9] for h in hits if h.to_tuple()[9] is not None]
    return None


def grounding_report(world, data, landscape, tol_cm=5.0):
    """Anchors aus dem JSON: Actor-Z muss Boden + ground_offset sein."""
    by_label = {_label(a): a for a in anchor_actors(world)}
    bad = []
    for a in data["anchors"]:
        if a.get("ground_offset") is None:
            continue
        actor = by_label.get(a["name"])
        if actor is None:
            bad.append("%s: fehlt" % a["name"])
            continue
        loc = actor.get_actor_location()
        gz = ground_z(world, loc.x, loc.y, z_from=loc.z + 20.0, only=landscape, ignore=[actor])
        if gz is None:
            bad.append("%s: kein Boden" % a["name"])
        elif abs(loc.z - (gz + a["ground_offset"])) > tol_cm:
            bad.append("%s: %.1f cm daneben" % (a["name"], loc.z - (gz + a["ground_offset"])))
    return bad
