"""Rechenkern des Dressings (M5c): Graybox-Requisiten (kind "keep") -> Liste echter Meshes. Kein `import unreal`.

Ein Item: source (Graybox-Name), mesh (Schlüssel in MESHES), x, y, yaw/pitch/roll (Grad), scale (sx, sy, sz) und
entweder z_rel (Unterkante über dem Gelände an x/y) oder z_abs (Unterkante absolut, für die Kulisse).
"""
import math
import random

_FAB = "/Game/_Staging/Imports/Fab/"
_PALMS = _FAB + "Tropical_Palm_Trees_Pack/Palm_Tree_%d"
_FERN = _FAB + "Megascans/Plants/Lady_Fern_wdvlditia/High/wdvlditia_tier_1/StaticMeshes/SM_wdvlditia_Var%s"

# size = Ausdehnung des Meshes (cm), z_min = Unterkante relativ zum Pivot.
MESHES = {"Palm%d" % i: dict(path=_PALMS % i, size=(105.0, 105.0, 189.0), z_min=-95.0) for i in range(1, 6)}
MESHES.update({"Fern" + v: dict(path=_FERN % v, size=s, z_min=z) for v, s, z in (
    ("A", (189.0, 194.0, 99.0), -5.0), ("E", (156.0, 175.0, 85.0), -2.0),
    ("F", (134.0, 132.0, 82.0), -4.0), ("H", (128.0, 159.0, 72.0), 0.0))})
MESHES.update({
    "Cliff": dict(path=_FAB + "Megascans/3D/Nordic_Coastal_Cliff_ulejebpfa/High/ulejebpfa_tier_1/StaticMeshes/ulejebpfa_tier_1",
                  size=(292.0, 202.0, 243.0), z_min=-9.0),
    "Stone": dict(path=_FAB + "Megascans/3D/Ancient_Temple_Stones_tixjegefa/High/tixjegefa_tier_1/StaticMeshes/tixjegefa_tier_1",
                  size=(190.0, 99.0, 68.0), z_min=-1.0),
    "Tower": dict(path=_FAB + "Ancient_Great_Tower/SM_BigTower1", size=(1456.0, 1456.0, 4384.0), z_min=-27.0),
    "Boat": dict(path=_FAB + "Shipwrecked_Boat/model", size=(349.0, 683.0, 131.0), z_min=0.0),
})
_ALEX = _FAB + "Megascans/Plants/Alexandra_Palm_ukgkcilia/High/ukgkcilia_tier_1/StaticMeshes/SM_ukgkcilia_Var%s"
_TROP = _FAB + "Megascans/Plants/Tropical_Palm_rkqjj/High/rkqjj_tier_1/StaticMeshes/SM_rkqjj_Var%s"
MESHES.update({"Bush" + k: dict(path=p, size=s, z_min=z) for k, p, s, z in (
    ("A", _ALEX % "A", (172.0, 115.0, 146.0), 0.0), ("B", _ALEX % "B", (96.0, 137.0, 173.0), 0.0),
    ("C", _ALEX % "C", (130.0, 112.0, 160.0), 0.0), ("TA", _TROP % "A", (331.0, 354.0, 180.0), -3.0),
    ("TB", _TROP % "B", (250.0, 233.0, 111.0), -4.0), ("TC", _TROP % "C", (329.0, 331.0, 156.0), -6.0))})
_PALM_KEYS = ["Palm%d" % i for i in range(1, 6)]
_FERN_KEYS = ["FernA", "FernE", "FernF", "FernH"]
_BUSH_KEYS = ["BushA", "BushB", "BushC", "BushTA", "BushTB", "BushTC"]

# Graybox-Requisiten ohne Ersatz (Wrack-Kleinteile passen nicht zum Boot-Mesh); werden gelöscht.
REMOVE_PREFIXES = ("Wreck_Mast", "Wreck_Crate")


def _yaw(box):
    return box["rot"][1]


def _to_world(box, lx, ly):
    a = math.radians(_yaw(box))
    cx, cy, _ = box["center"]
    return cx + lx * math.cos(a) - ly * math.sin(a), cy + lx * math.sin(a) + ly * math.cos(a)


def _item(source, mesh, x, y, scale, yaw=0.0, z_rel=0.0, z_abs=None, pitch=0.0, roll=0.0):
    it = dict(source=source, mesh=mesh, x=x, y=y, yaw=yaw, pitch=pitch, roll=roll, scale=tuple(scale))
    if z_abs is None:
        it["z_rel"] = z_rel
    else:
        it["z_abs"] = z_abs
    return it


def _ferns(rng, source, x, y, n, r0, r1):
    out = []
    for _ in range(n):
        a, r = rng.uniform(0, 2 * math.pi), rng.uniform(r0, r1)
        s = rng.uniform(0.8, 1.2)
        out.append(_item(source, rng.choice(_FERN_KEYS), x + r * math.cos(a), y + r * math.sin(a), (s, s, s), rng.uniform(0, 360), -5.0))
    return out


def _palm(rng, source, x, y, height):
    s = height / MESHES["Palm1"]["size"][2] * rng.uniform(0.9, 1.1)
    return _item(source, rng.choice(_PALM_KEYS), x, y, (s, s, s), rng.uniform(0, 360), -10.0)


def _band(rng, box):
    """Dichter Palmen-/Farnstreifen im Box-Grundriss (lokal x = Länge, y = Tiefe)."""
    hx, hy, hz = box["half"]
    out = []
    for row, ly0 in enumerate((-0.45 * hy, 0.45 * hy)):
        lx = -hx + 200.0 + row * 200.0
        while lx <= hx - 200.0:
            ly = max(-hy + 100.0, min(hy - 100.0, ly0 + rng.uniform(-80.0, 80.0)))
            x, y = _to_world(box, lx, ly)
            out.append(_palm(rng, box["name"], x, y, rng.uniform(800.0, 1200.0)))
            lx += rng.uniform(350.0, 550.0)
    lx = -hx + 100.0
    while lx <= hx - 100.0:
        ly = rng.uniform(-hy + 100.0, hy - 100.0)
        x, y = _to_world(box, lx, ly)
        s = rng.uniform(0.9, 1.4)
        out.append(_item(box["name"], rng.choice(_FERN_KEYS), x, y, (s, s, s), rng.uniform(0, 360), -5.0))
        lx += rng.uniform(120.0, 220.0)
    return out


def _stack(box, base_rel):
    """Säule aus Tempelsteinen bis zur Box-Oberkante."""
    hx, hy, hz = box["half"]
    sz = MESHES["Stone"]["size"]
    n = max(1, math.ceil(2 * hz / 100.0))
    step = 2 * hz / n
    cx, cy, _ = box["center"]
    return [_item(box["name"], "Stone", cx, cy, (2 * hx / sz[0], 2 * hy / sz[1], step / sz[2]),
                  _yaw(box) + (3.0 if k % 2 else -3.0), base_rel + k * step) for k in range(n)]


def _lintel(box, base_rel):
    """Sturz: Steine entlang der lokalen y-Achse."""
    hx, hy, hz = box["half"]
    sz = MESHES["Stone"]["size"]
    n = max(1, math.ceil(2 * hy / sz[0]))
    seg = 2 * hy / n
    out = []
    for k in range(n):
        x, y = _to_world(box, 0.0, -hy + seg * (k + 0.5))
        out.append(_item(box["name"], "Stone", x, y, (seg / sz[0], 2 * hx / sz[1], 2 * hz / sz[2]), _yaw(box) + 90.0, base_rel))
    return out


def _thicket(rng, box):
    """Dschungel-Dickicht als Foliage: Palmen, Palmbüsche, Farne gestreut im Box-Grundriss (mit Rand)."""
    hx, hy, _ = box["half"]
    name = box["name"]

    def spot(margin):
        return _to_world(box, rng.uniform(-hx + margin, hx - margin), rng.uniform(-hy + margin, hy - margin))

    out = []
    for _ in range(rng.randint(5, 7)):
        out.append(_palm(rng, name, *spot(150.0), rng.uniform(800.0, 1500.0)))
    for _ in range(rng.randint(12, 16)):
        s = rng.uniform(1.8, 3.2)
        out.append(_item(name, rng.choice(_BUSH_KEYS), *spot(100.0), (s, s, s), rng.uniform(0, 360), -5.0))
    for _ in range(rng.randint(10, 14)):
        s = rng.uniform(1.2, 2.0)
        out.append(_item(name, rng.choice(_FERN_KEYS), *spot(80.0), (s, s, s), rng.uniform(0, 360), -5.0))
    for it in out:
        it["foliage"] = True
    return out


def _ruin(rng, box):
    """Gebrochene Mauer aus Tempelsteinen: Säulen entlang lokal x, Krone zufällig abgebrochen."""
    hx, hy, hz = box["half"]
    sz = MESHES["Stone"]["size"]
    cols = max(2, math.ceil(2 * hx / sz[0]))
    seg = 2 * hx / cols
    layers = max(2, math.ceil(2 * hz / 80.0))
    step = 2 * hz / layers
    out = []
    for c in range(cols):
        n = max(1, round(layers * rng.uniform(0.35, 1.0)))
        x, y = _to_world(box, -hx + seg * (c + 0.5), 0.0)
        for k in range(n):
            out.append(_item(box["name"], "Stone", x, y, (seg / sz[0], 2 * hy / sz[1], step / sz[2]),
                             _yaw(box) + rng.uniform(-4.0, 4.0), k * step))
    # heruntergefallene Steine und Farne am Fuß
    for _ in range(2):
        x, y = _to_world(box, rng.uniform(-hx, hx), rng.choice((-1, 1)) * (hy + rng.uniform(60.0, 160.0)))
        out.append(_item(box["name"], "Stone", x, y, (0.8, 0.8, 0.8), rng.uniform(0, 360), -10.0,
                         pitch=rng.uniform(-15.0, 15.0)))
    out += _ferns(rng, box["name"], *box["center"][:2], 3, hx * 0.6, hx + 150.0)
    return out


def _slabs(rng, box):
    """Begehbare Platte/Rampe mit Steinplatten belegen; Oberkante = Box-Oberkante, Höhe relativ zur Box-Mitte (z_src)."""
    hx, hy, hz = box["half"]
    sz = MESHES["Stone"]["size"]
    pitch = box["rot"][0]
    p = math.radians(pitch)
    nx, ny = max(1, round(2 * hx / 200.0)), max(1, round(2 * hy / 200.0))
    tx, ty = 2 * hx / nx, 2 * hy / ny
    thick = min(2 * hz, 60.0)
    out = []
    for i in range(nx):
        lx = -hx + tx * (i + 0.5)
        for j in range(ny):
            ly = -hy + ty * (j + 0.5)
            x, y = _to_world(box, lx, ly)
            top = lx * math.sin(p) + hz * math.cos(p)
            it = _item(box["name"], "Stone", x, y, (tx * 1.04 / sz[0], ty * 1.04 / sz[1], thick / sz[2]),
                       _yaw(box) + rng.choice((0.0, 180.0)), pitch=pitch)
            del it["z_rel"]
            it["z_src"] = top - thick
            out.append(it)
    return out


def plan_box(box, seed=1, ref_bottom=None):
    """Items für eine Graybox-Requisite. ref_bottom: Unterkante des Bezugs (Torpfosten) für schwebende Teile."""
    rng = random.Random("%s:%d" % (box["name"], seed))
    name = box["name"]
    cx, cy, cz = box["center"]
    hx, hy, hz = box["half"]
    if name.startswith("Palm"):
        return [_palm(rng, name, cx, cy, 2 * hz)] + _ferns(rng, name, cx, cy, 2, 150.0, 300.0)
    if name.startswith("Tree"):
        s = rng.uniform(1.5, 2.2)
        bush = _item(name, rng.choice(_BUSH_KEYS), cx + rng.uniform(-150, 150), cy + rng.uniform(-150, 150),
                     (s, s, s), rng.uniform(0, 360), -5.0)
        return [_palm(rng, name, cx, cy, 2 * hz * 1.3), bush] + _ferns(rng, name, cx, cy, 3, 150.0, 350.0)
    if name.startswith("Thicket"):
        return _thicket(rng, box)
    if name.startswith("Ruin"):
        return _ruin(rng, box)
    if name.startswith("ViewRuin"):
        return _slabs(rng, box)
    if name.startswith("JungleEdge"):
        return _band(rng, box)
    if name.startswith("Boulder"):
        sz = MESHES["Cliff"]["size"]
        k = rng.uniform(0.9, 1.1)
        return [_item(name, "Cliff", cx, cy, (2 * hx / sz[0] * k, 2 * hy / sz[1] * k, 2 * hz / sz[2] * k),
                      _yaw(box) + rng.uniform(-20.0, 20.0), -0.15 * 2 * hz)]
    if name.startswith("Wreck_Hull"):
        # Das Scan-Mesh bringt eine Sandplatte mit: tief einsinken lassen.
        return [_item(name, "Boat", cx, cy, (1.8, 1.8, 1.8), _yaw(box) + 90.0, -70.0, roll=3.0)]
    if name.startswith("Gate_") and ("_PostL" in name or "_PostR" in name):
        return _stack(box, 0.0)
    if name.startswith("Gate_") and name.endswith("_Lintel"):
        base = (cz - hz) - (ref_bottom if ref_bottom is not None else 0.0)
        return _lintel(box, base)
    if name.startswith("Backdrop_Tower"):
        s = 2 * hz / MESHES["Tower"]["size"][2]
        return [_item(name, "Tower", cx, cy, (s, s, s), _yaw(box), z_abs=cz - hz)]
    if name.startswith("Backdrop_Mountain"):
        sz = MESHES["Cliff"]["size"]
        out = []
        for k, off in enumerate((-0.45, 0.0, 0.45)):
            x, y = _to_world(box, off * hx, rng.uniform(-0.2, 0.2) * hy)
            f = (0.7, 1.0, 0.8)[k]
            out.append(_item(name, "Cliff", x, y, (0.7 * hx / sz[0], 1.2 * hy / sz[1], 2 * hz * f / sz[2]),
                             _yaw(box) + rng.uniform(-30.0, 30.0), z_abs=cz - hz - 500.0))
        return out
    return []


def plan_map(data, seed=1):
    """-> dict(items, hide, remove). hide: Graybox bleibt als unsichtbare Kollision; remove: wird gelöscht."""
    boxes = {b["name"]: b for b in data["boxes"] if b["kind"] == "keep"}
    items, hide, remove = [], [], []
    for name in sorted(boxes):
        b = boxes[name]
        if name.startswith(REMOVE_PREFIXES):
            remove.append(name)
            continue
        ref = None
        if name.endswith("_Lintel"):
            post = boxes.get(name[: -len("_Lintel")] + "_PostL")
            ref = post["center"][2] - post["half"][2] if post else None
        items += plan_box(b, seed, ref)
        hide.append(name)
    return dict(items=items, hide=hide, remove=remove)
