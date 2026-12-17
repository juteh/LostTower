"""Rechenkern des Gelände-Generators (M5b). Kein `import unreal` – mit Engine-Python per unittest testbar.

Einheiten: cm, Grad. Grid: Zeilen-major, i = y * nx + x, Zelle (x, y) liegt bei origin + (x, y) * cell.
"""
import math
from collections import deque

LAYERS = ("Sand", "WetSand", "ForestFloor", "Grass", "Rock", "Path")

# Präfix -> Kind; längster passender Präfix gewinnt.
_PREFIXES = {
    "path": ("GatePath", "Path", "Ramp", "Ledge_Ramp"),
    "ground": ("Beach", "Ledge", "ArenaFloor", "JungleGround", "StartArea", "Terrace", "Plateau", "EliteLedge", "ViewLedge"),
    "wall": ("Cliff_", "Massif_", "Rim_", "EliteLedge_Rim", "ViewLedge_Rim"),
    "bound": ("Bound_",),
    "sea": ("ShallowWater",),
    "keep": ("Backdrop_", "Boulder", "Gate_", "JungleEdge_", "Palm", "Wreck_", "Ruin", "Thicket", "Tree", "ViewRuin_", "TowerBase"),
}
_TERRAIN_KINDS = ("ground", "path", "wall", "bound", "sea")
_SEA_DEPTH_CM = 30.0
_STEP = 63


def classify(label):
    best = None
    for kind, prefixes in _PREFIXES.items():
        for p in prefixes:
            if label.startswith(p) and (best is None or len(p) > len(best[1])):
                best = (kind, p)
    if best is None:
        raise ValueError(label)
    return best[0]


def _axes(rot):
    p, y, r = (math.radians(a) for a in rot)
    sp, cp, sy, cy, sr, cr = math.sin(p), math.cos(p), math.sin(y), math.cos(y), math.sin(r), math.cos(r)
    ax = (cp * cy, cp * sy, sp)
    ay = (sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp)
    az = (-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp)
    return ax, ay, az


def top_z(box, x, y):
    """Höhe, an der ein senkrechter Strahl von oben die (gedrehte) Box trifft, sonst None."""
    cx, cy, cz = box["center"]
    axes = _axes(box["rot"])
    top = cz + 1.0e6
    rel = (x - cx, y - cy, top - cz)
    t_min, t_max = -math.inf, math.inf
    for a, half in zip(axes, box["half"]):
        o = rel[0] * a[0] + rel[1] * a[1] + rel[2] * a[2]
        d = -a[2]
        if abs(d) < 1e-9:
            if abs(o) > half:
                return None
            continue
        t1, t2 = (-half - o) / d, (half - o) / d
        if t1 > t2:
            t1, t2 = t2, t1
        t_min, t_max = max(t_min, t1), min(t_max, t2)
        if t_min > t_max:
            return None
    return top - t_min


def _xy_bounds(box):
    ex = ey = 0.0
    for a, half in zip(_axes(box["rot"]), box["half"]):
        ex += abs(a[0]) * half
        ey += abs(a[1]) * half
    cx, cy, _ = box["center"]
    return cx - ex, cy - ey, cx + ex, cy + ey


def _round_up(n):
    k = max(1, math.ceil((n - 1) / _STEP))
    return k * _STEP + 1


def box_top(box):
    """Höchster Punkt der (gedrehten) Box."""
    return box["center"][2] + sum(abs(a[2]) * half for a, half in zip(_axes(box["rot"]), box["half"]))


def make_grid(boxes, anchors, margin_cm=10000, frame=None):
    """Grid um alle Gelände-Boxen und Anchors plus Rand. `frame` (origin, nx, ny) eines vorhandenen
    Landscapes ersetzt die Berechnung; liegt Inhalt außerhalb, gibt es ValueError."""
    xs, ys = [], []
    for b in boxes:
        if b["kind"] in _TERRAIN_KINDS:
            x0, y0, x1, y1 = _xy_bounds(b)
            xs += [x0, x1]
            ys += [y0, y1]
    for a in anchors:
        xs.append(a["x"])
        ys.append(a["y"])
    cell = 100
    if frame is not None:
        x0, y0 = frame["origin"]
        nx, ny = frame["nx"], frame["ny"]
        if min(xs) < x0 or min(ys) < y0 or max(xs) > x0 + (nx - 1) * cell or max(ys) > y0 + (ny - 1) * cell:
            raise ValueError("Graybox reicht über das vorhandene Landscape hinaus (%.0f..%.0f / %.0f..%.0f)"
                             % (min(xs), max(xs), min(ys), max(ys)))
    else:
        x0, y0 = min(xs) - margin_cm, min(ys) - margin_cm
        nx = _round_up(int(math.ceil((max(xs) + margin_cm - x0) / cell)) + 1)
        ny = _round_up(int(math.ceil((max(ys) + margin_cm - y0) / cell)) + 1)
    n = nx * ny
    return dict(origin=(x0, y0), cell=cell, nx=nx, ny=ny, h=[0.0] * n, kind=["outside"] * n, locked=set(), arena=set())


def index_at(grid, x, y):
    ix = int(round((x - grid["origin"][0]) / grid["cell"]))
    iy = int(round((y - grid["origin"][1]) / grid["cell"]))
    if not (0 <= ix < grid["nx"] and 0 <= iy < grid["ny"]):
        return None
    return iy * grid["nx"] + ix


def _cells_of(grid, box):
    x0, y0, x1, y1 = _xy_bounds(box)
    ox, oy, c = grid["origin"][0], grid["origin"][1], grid["cell"]
    for iy in range(max(0, int(math.floor((y0 - oy) / c))), min(grid["ny"], int(math.ceil((y1 - oy) / c)) + 1)):
        for ix in range(max(0, int(math.floor((x0 - ox) / c))), min(grid["nx"], int(math.ceil((x1 - ox) / c)) + 1)):
            z = top_z(box, ox + ix * c, oy + iy * c)
            if z is not None:
                yield iy * grid["nx"] + ix, z


def rasterize(grid, boxes):
    h, kind = grid["h"], grid["kind"]
    ground = {}
    for b in boxes:
        if b["kind"] in ("ground", "path"):
            for i, z in _cells_of(grid, b):
                if i not in ground or z > ground[i][0] or (z == ground[i][0] and b["kind"] == "path"):
                    ground[i] = (z, b["kind"])
                if b["name"].startswith("ArenaFloor"):
                    grid["arena"].add(i)
                    grid["locked"].add(i)
    for i, (z, k) in ground.items():
        h[i], kind[i] = z, k
    for b in boxes:
        if b["kind"] == "sea":
            for i, z in _cells_of(grid, b):
                if i not in ground:
                    h[i], kind[i] = z - _SEA_DEPTH_CM, "sea"
    # Nur Wände heben das Gelände an; Grenzen (bound) bleiben unsichtbare Wände ohne Geländeform.
    tops = {}
    for b in boxes:
        if b["kind"] == "wall":
            for i, z in _cells_of(grid, b):
                if i not in tops or z > tops[i][0]:
                    tops[i] = (z, b["kind"])
    for i, (z, k) in tops.items():
        h[i], kind[i] = z, k


def _neighbors(grid, i):
    nx, ny = grid["nx"], grid["ny"]
    x, y = i % nx, i // nx
    if x > 0:
        yield i - 1
    if x < nx - 1:
        yield i + 1
    if y > 0:
        yield i - nx
    if y < ny - 1:
        yield i + nx


def fill_outside(grid, edge_z, falloff_cm=5000, edge_by_kind=None):
    """Außenzellen: Höhe der nächsten bekannten Zelle, mit der Entfernung weich gegen ein Ziel.
    Ziel = edge_by_kind[Art der nächsten bekannten Zelle], sonst edge_z (z. B. Meer fällt ab, Land steigt)."""
    h, kind = grid["h"], grid["kind"]
    edge_by_kind = edge_by_kind or {}
    dist, near, src = {}, {}, {}
    q = deque()
    for i, k in enumerate(kind):
        if k != "outside":
            dist[i], near[i], src[i] = 0, h[i], k
            q.append(i)
    while q:
        i = q.popleft()
        for j in _neighbors(grid, i):
            if j not in dist:
                dist[j], near[j], src[j] = dist[i] + 1, near[i], src[i]
                q.append(j)
    for i, k in enumerate(kind):
        if k == "outside":
            if i not in near:
                h[i] = edge_z
                continue
            target = edge_by_kind.get(src[i], edge_z)
            t = min(1.0, dist[i] * grid["cell"] / falloff_cm)
            t = t * t * (3.0 - 2.0 * t)
            h[i] = near[i] + (target - near[i]) * t


def lock_cells(grid, locks):
    out = set(grid["locked"])
    c = grid["cell"]
    for (x, y, r) in locks:
        rc = int(math.ceil(r / c))
        ci = index_at(grid, x, y)
        if ci is None:
            continue
        cx, cy = ci % grid["nx"], ci // grid["nx"]
        for iy in range(max(0, cy - rc), min(grid["ny"], cy + rc + 1)):
            for ix in range(max(0, cx - rc), min(grid["nx"], cx + rc + 1)):
                if (ix - cx) ** 2 + (iy - cy) ** 2 <= rc * rc:
                    out.add(iy * grid["nx"] + ix)
    return out


def smooth(grid, locks, radius_cells=4, max_diff_cm=60):
    """Bilaterale Glättung (getrennt in X und Y): nur Nachbarn mit |dh| <= max_diff_cm zählen.
    Stufen bleiben scharf, Wände/Bounds und gelockte Zellen unverändert."""
    fixed = lock_cells(grid, locks)
    nx, ny, kind = grid["nx"], grid["ny"], grid["kind"]
    soft = [k in ("ground", "path", "sea", "outside") for k in kind]
    weights = [math.exp(-(d * d) / (2.0 * (radius_cells / 2.0) ** 2)) for d in range(radius_cells + 1)]
    for axis in (0, 1):
        src = grid["h"]
        dst = list(src)
        for i in range(nx * ny):
            if not soft[i] or i in fixed or kind[i] == "sea":  # Meeresprofil kommt fertig aus shape_sea
                continue
            x, y = i % nx, i // nx
            acc, wsum = 0.0, 0.0
            for d in range(-radius_cells, radius_cells + 1):
                if axis == 0:
                    xx, yy = x + d, y
                else:
                    xx, yy = x, y + d
                if not (0 <= xx < nx and 0 <= yy < ny):
                    continue
                j = yy * nx + xx
                if not soft[j] or abs(src[j] - src[i]) > max_diff_cm:
                    continue
                w = weights[abs(d)]
                acc += w * src[j]
                wsum += w
            dst[i] = acc / wsum
        grid["h"] = dst


def _hash(ix, iy, seed):
    n = (ix * 374761393 + iy * 668265263 + seed * 2147483647) & 0xFFFFFFFF
    n = ((n ^ (n >> 13)) * 1274126177) & 0xFFFFFFFF
    return ((n ^ (n >> 16)) & 0xFFFF) / 65535.0


def value_noise(x, y, wavelength, seed):
    """Glattes Rauschen in [0, 1]."""
    fx, fy = x / wavelength, y / wavelength
    ix, iy = math.floor(fx), math.floor(fy)
    tx, ty = fx - ix, fy - iy
    tx, ty = tx * tx * (3 - 2 * tx), ty * ty * (3 - 2 * ty)
    a, b = _hash(ix, iy, seed), _hash(ix + 1, iy, seed)
    c, d = _hash(ix, iy + 1, seed), _hash(ix + 1, iy + 1, seed)
    return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * ty


def add_noise(grid, locks, seed):
    """Boden ±30 cm (8 m), Außen ±150 cm (20 m), Wandoberkanten 0..+300 cm (15 m). Pfade und Locks bleiben."""
    fixed = lock_cells(grid, locks)
    nx, c, (ox, oy) = grid["nx"], grid["cell"], grid["origin"]
    h = grid["h"]
    for i, k in enumerate(grid["kind"]):
        if i in fixed or k in ("path", "sea"):
            continue
        x, y = ox + (i % nx) * c, oy + (i // nx) * c
        if k == "ground":
            calm = 1.0
            if "shore_dist" in grid and grid["shore_dist"][i] > 0:
                calm = min(1.0, (grid["shore_dist"][i] - 1) / SHORE_CALM_CELLS)
            h[i] += (value_noise(x, y, 800.0, seed) * 2.0 - 1.0) * 30.0 * calm
        elif k == "outside":
            h[i] += (value_noise(x, y, 2000.0, seed + 1) * 2.0 - 1.0) * 150.0
        elif k == "wall":
            h[i] += value_noise(x, y, 1500.0, seed + 2) * 300.0


def slope_deg(grid, i):
    """Steilster Anstieg zu einem der 4 Nachbarn (Landscape-Dreiecke liegen zwischen Nachbarvertices)."""
    h = grid["h"]
    m = max((abs(h[j] - h[i]) for j in _neighbors(grid, i)), default=0.0)
    return math.degrees(math.atan(m / grid["cell"]))


WET_SAND_CELLS = 6


def _within(grid, seeds, max_cells):
    """Zellen mit höchstens max_cells Schritten Abstand zu einer der Startzellen."""
    dist = {i: 0 for i in seeds}
    q = deque(seeds)
    while q:
        i = q.popleft()
        if dist[i] >= max_cells:
            continue
        for j in _neighbors(grid, i):
            if j not in dist:
                dist[j] = dist[i] + 1
                q.append(j)
    return dist


def paint_weights(grid, biome, water_z, seed):
    n = grid["nx"] * grid["ny"]
    nx, c, (ox, oy) = grid["nx"], grid["cell"], grid["origin"]
    w = {l: [0] * n for l in LAYERS}
    kind, h = grid["kind"], grid["h"]
    path_edge = set()
    for i in range(n):
        if kind[i] == "path":
            path_edge.update(j for j in _neighbors(grid, i) if kind[j] != "path")
    near_water = _within(grid, [i for i in range(n) if kind[i] == "sea" or
                                (water_z is not None and kind[i] == "outside" and h[i] < water_z)], WET_SAND_CELLS)
    for i in range(n):
        k = kind[i]
        if k in ("wall", "bound") or slope_deg(grid, i) > 40.0:
            w["Rock"][i] = 255
            continue
        if k == "path":
            w["Path"][i] = 255
            continue
        x, y = ox + (i % nx) * c, oy + (i // nx) * c
        if biome == "bay":
            base = "WetSand" if i in near_water else "Sand"
        elif biome == "jungle":
            base = "Grass" if i in grid["arena"] or value_noise(x, y, 1200.0, seed) > 0.68 else "ForestFloor"
        elif biome == "mountain":
            base = "Path" if value_noise(x, y, 1000.0, seed) > 0.62 else "Rock"
        else:
            raise ValueError(biome)
        if i in path_edge:
            w["Path"][i] = 128
            w[base][i] += 127
        else:
            w[base][i] = 255
    return w


def low_walls(grid, boxes, min_cm=300):
    """Wand-Boxen, deren Oberkante weniger als min_cm über dem höchsten Boden direkt daneben liegt."""
    out = []
    for b in boxes:
        if b["kind"] != "wall":
            continue
        cells = dict(_cells_of(grid, b))
        if not cells:
            continue
        top = max(cells.values())
        ring = set()
        for i in cells:
            for j in _neighbors(grid, i):
                for k in _neighbors(grid, j):
                    if k not in cells and grid["kind"][k] in ("ground", "path"):
                        ring.add(k)
        if ring and top - max(grid["h"][k] for k in ring) < min_cm:
            out.append(b["name"])
    return out


def sample_height(grid, x, y):
    """Bilinear interpolierte Höhe an (x, y)."""
    fx = (x - grid["origin"][0]) / grid["cell"]
    fy = (y - grid["origin"][1]) / grid["cell"]
    ix = min(max(int(math.floor(fx)), 0), grid["nx"] - 2)
    iy = min(max(int(math.floor(fy)), 0), grid["ny"] - 2)
    tx, ty = fx - ix, fy - iy
    nx, h = grid["nx"], grid["h"]
    a, b = h[iy * nx + ix], h[iy * nx + ix + 1]
    c, d = h[(iy + 1) * nx + ix], h[(iy + 1) * nx + ix + 1]
    return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * ty


SEA_FLOOR_BELOW_WATER_CM = 400.0
WADE_CM = 600.0          # Uferstreifen, in dem der Held watet; dort steht Bound_Sea
WADE_DEPTH_CM = 40.0     # Tiefe am Ende des Uferstreifens (Grenze ohne Schwimmen)
SEA_DROP_CM = 2000.0     # danach Abfall auf SEA_FLOOR_BELOW_WATER_CM
BEACH_SLOPE = 0.06       # Strand steigt ab der Wasserlinie mit 6 % an (bis er seine Graybox-Höhe erreicht)
SHORE_CALM_CELLS = 10    # Bodenrauschen blendet auf diesen Zellen vom Ufer aus ein (keine Sandinseln)


def _bfs(grid, sources, into):
    nx, ny, kind = grid["nx"], grid["ny"], grid["kind"]
    dist = [-1] * (nx * ny)
    q = deque()
    for i in sources:
        dist[i] = 0
        q.append(i)
    while q:
        i = q.popleft()
        x, y = i % nx, i // nx
        for j in ((i - 1) if x > 0 else -1, (i + 1) if x < nx - 1 else -1, (i - nx) if y > 0 else -1, (i + nx) if y < ny - 1 else -1):
            if j >= 0 and dist[j] < 0 and kind[j] in into:
                dist[j] = dist[i] + 1
                q.append(j)
    return dist


def shape_sea(grid, water_z):
    """Meeresboden nach Abstand zum Land: flacher Uferstreifen bis WADE_DEPTH_CM, dann Abfall in die Tiefe.
    Der Strand läuft mit BEACH_SLOPE ins Wasser; grid["shore_dist"] (Zellen bis zum Meer) dämpft später das Rauschen."""
    kind, h = grid["kind"], grid["h"]
    n = len(kind)
    dist = _bfs(grid, [i for i in range(n) if kind[i] not in ("sea", "outside")], ("sea",))
    shore = _bfs(grid, [i for i in range(n) if kind[i] == "sea"], ("ground",))
    grid["shore_dist"] = shore
    for i in range(n):
        # nur flacher Strand (bis 1 m über Wasser), keine Felsbänke am Ufer
        if kind[i] == "ground" and 0 < shore[i] and i not in grid["locked"] and h[i] < water_z + 100.0:
            h[i] = min(h[i], water_z + 2.0 + (shore[i] - 1) * grid["cell"] * BEACH_SLOPE)
    for i, k in enumerate(kind):
        if k != "sea" or dist[i] < 1:
            continue
        d = (dist[i] - 1) * grid["cell"]
        if d <= WADE_CM:
            depth = 5.0 + (WADE_DEPTH_CM - 5.0) * d / WADE_CM
        else:
            t = min(1.0, (d - WADE_CM) / SEA_DROP_CM)
            depth = WADE_DEPTH_CM + (SEA_FLOOR_BELOW_WATER_CM - WADE_DEPTH_CM) * t * t * (3.0 - 2.0 * t)
        h[i] = water_z - depth
HILL_ABOVE_WALLS_CM = 500.0


def generate(data, seed=1, frame=None):
    """Graybox-JSON -> (grid, weights, low_wall_names). Reihenfolge: Raster, Außen, Glätten, Rauschen, Gewichte.
    `frame`: siehe make_grid (Rahmen eines vorhandenen Landscapes)."""
    boxes = data["boxes"]
    anchors = data["anchors"]
    grid = make_grid(boxes, anchors, frame=frame)
    rasterize(grid, boxes)
    if data.get("water_z") is not None:
        shape_sea(grid, data["water_z"])
    # Außenring über der höchsten Wand- oder Grenzkante (Grenzen rastern nicht, zählen hier aber mit).
    tops = [box_top(b) for b in boxes if b["kind"] in ("wall", "bound")]
    hill = (max(tops) if tops else max(grid["h"])) + HILL_ABOVE_WALLS_CM
    by_kind = {}
    if data.get("water_z") is not None:
        by_kind["sea"] = data["water_z"] - SEA_FLOOR_BELOW_WATER_CM
    fill_outside(grid, edge_z=hill, edge_by_kind=by_kind)
    locks = [(a["x"], a["y"], a.get("lock_r", 400.0)) for a in anchors if a.get("ground_offset") is not None]
    smooth(grid, locks)
    add_noise(grid, locks, seed)
    weights = paint_weights(grid, data["biome"], data.get("water_z"), seed)
    return grid, weights, low_walls(grid, boxes)
