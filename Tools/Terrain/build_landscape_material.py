"""Baut M_Landscape_Island und die Layer-Infos (M5b Task 2). Im Editor ausführen:
exec(open(r'<Projekt>/Tools/Terrain/build_landscape_material.py').read()); build()

Aufbau: pro Layer Basisfarbe (zwei Kachelgrößen gegen Muster), Normal, Rauheit aus ORM.G, gewichtet über
LandscapeLayerSample. Fels = max(gemaltes Rock-Gewicht, Hangmaske(RockSlopeDeg)).
Alle Texturen nutzen Shared:Wrap-Sampler (18+ Texturen > 16 Sampler).
"""
import unreal

ROOT = "/Game/LostTower/World/Landscape"
MAT = ROOT + "/M_Landscape_Island"
STAGING = "/Game/_Staging/Imports/Fab/Megascans/Surfaces/"
LAYERS = ("Sand", "WetSand", "ForestFloor", "Grass", "Rock", "Path")
SETS = {
    "Sand": ("Beach_Sand_uinladeo", "uinladeo", 4.0),
    "WetSand": ("Thai_Wet_Beach_Sand_teikafuk", "teikafuk", 4.0),
    "ForestFloor": ("Forest_Floor_ubyjceikw", "ubyjceikw", 3.0),
    "Grass": ("Wild_Grass_pjwgW0", "pjwgW0", 3.0),
    "Rock": ("Rock_Cliff_xccibbi", "xccibbi", 6.0),
    "Path": ("Gravel_on_Soil_okosdmp0", "okosdmp0", 3.0),
}

MEL = unreal.MaterialEditingLibrary
SHARED_WRAP = unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS


def _tex(layer, suffix):
    folder, sid, _ = SETS[layer]
    return unreal.load_asset("%s%s/High/%s_tier_1/Textures/T_%s_4K_%s" % (STAGING, folder, sid, sid, suffix))


class _G:
    def __init__(self, mat):
        self.m = mat

    def node(self, cls, x, y, **props):
        n = MEL.create_material_expression(self.m, cls, x, y)
        for k, v in props.items():
            n.set_editor_property(k, v)
        return n

    def link(self, a, out, b, inp):
        if not MEL.connect_material_expressions(a, out, b, inp):
            raise RuntimeError("link failed %s.%s -> %s.%s" % (a.get_name(), out, b.get_name(), inp))

    def binop(self, cls, a, a_out, b, b_out, x, y):
        n = self.node(cls, x, y)
        self.link(a, a_out, n, "A")
        self.link(b, b_out, n, "B")
        return n

    def scalar(self, name, value, x, y, group="Landscape"):
        return self.node(unreal.MaterialExpressionScalarParameter, x, y, parameter_name=name, default_value=value, group=group)

    def sample(self, layer, suffix, uv, x, y, sampler_type):
        n = self.node(unreal.MaterialExpressionTextureSampleParameter2D, x, y,
                      parameter_name="%s_%s" % (layer, suffix), texture=_tex(layer, suffix),
                      sampler_source=SHARED_WRAP, sampler_type=sampler_type, group=layer)
        self.link(uv, "", n, "UVs")
        return n


def _layer(g, layer, world_uv, macro, row):
    """Liefert (basecolor_node, normal_node, roughness_node) eines Layers."""
    y = row * 700
    tiling = g.scalar(layer + "Tiling", SETS[layer][2], -2600, y, group=layer)
    to_m = g.node(unreal.MaterialExpressionMultiply, -2400, y, const_b=100.0)
    g.link(tiling, "", to_m, "A")
    uv = g.binop(unreal.MaterialExpressionDivide, world_uv, "", to_m, "", -2200, y)
    uv_macro = g.node(unreal.MaterialExpressionMultiply, -2200, y + 150, const_b=0.23)
    g.link(uv, "", uv_macro, "A")
    color = unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
    b1 = g.sample(layer, "B", uv, -1900, y, color)
    b2 = g.sample(layer, "B", uv_macro, -1900, y + 220, color)
    n = g.sample(layer, "N", uv, -1900, y + 440, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    orm = g.sample(layer, "ORM", uv, -1900, y + 660, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    alpha = g.node(unreal.MaterialExpressionMultiply, -1600, y + 120, const_b=0.5)
    g.link(macro, "", alpha, "A")
    bc = g.node(unreal.MaterialExpressionLinearInterpolate, -1400, y)
    g.link(b1, "RGB", bc, "A")
    g.link(b2, "RGB", bc, "B")
    g.link(alpha, "", bc, "Alpha")
    return bc, (n, "RGB"), (orm, "G")


def _face_normal_abs(g, wp, x, y):
    """|Flächen-Normale| pro Pixel aus DDX/DDY der Weltposition. Landscape-Vertex-Normalen sind an
    1-Quad-Steilwänden gemittelt und zeigen fast nach oben – damit würden Steilwände verschmiert."""
    dx = g.node(unreal.MaterialExpressionDDX, x, y)
    g.link(wp, "", dx, "")
    dy = g.node(unreal.MaterialExpressionDDY, x, y + 100)
    g.link(wp, "", dy, "")
    cr = g.binop(unreal.MaterialExpressionCrossProduct, dx, "", dy, "", x + 150, y)
    nn = g.node(unreal.MaterialExpressionNormalize, x + 300, y)
    g.link(cr, "", nn, "VectorInput")
    ab = g.node(unreal.MaterialExpressionAbs, x + 450, y)
    g.link(nn, "", ab, "")
    return ab


def _rock_triplanar(g, wp, row):
    """Fels aus drei Richtungen projiziert (gegen Streifen an Steilwänden). Gewichte = |Normal| normiert."""
    layer = "Rock"
    y = row * 700
    tiling = g.scalar(layer + "Tiling", SETS[layer][2], -3000, y, group=layer)
    to_m = g.node(unreal.MaterialExpressionMultiply, -2800, y, const_b=100.0)
    g.link(tiling, "", to_m, "A")
    uvs = []
    for k, (r, gg, b) in enumerate(((True, True, False), (True, False, True), (False, True, True))):
        m = g.node(unreal.MaterialExpressionComponentMask, -2600, y + k * 120, r=r, g=gg, b=b, a=False)
        g.link(wp, "", m, "")
        uvs.append(g.binop(unreal.MaterialExpressionDivide, m, "", to_m, "", -2400, y + k * 120))
    absn = _face_normal_abs(g, wp, -2900, y + 400)
    ws = []
    for k, (r, gg, b) in enumerate(((False, False, True), (False, True, False), (True, False, False))):
        m = g.node(unreal.MaterialExpressionComponentMask, -2300, y + 400 + k * 80, r=r, g=gg, b=b, a=False)
        g.link(absn, "", m, "")
        ws.append(m)
    total = g.binop(unreal.MaterialExpressionAdd, g.binop(unreal.MaterialExpressionAdd, ws[0], "", ws[1], "", -2150, y + 400), "", ws[2], "", -2000, y + 400)
    wn = [g.binop(unreal.MaterialExpressionDivide, w, "", total, "", -1900, y + 400 + k * 80) for k, w in enumerate(ws)]

    def tri(suffix, out, st, yy):
        items = [(g.sample(layer, suffix, uv, -1700, yy + k * 200, st), out) for k, uv in enumerate(uvs)]
        return _weighted_sum(g, items, wn, -1450, yy)

    bc = tri("B", "RGB", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, y)
    n = tri("N", "RGB", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, y + 700)
    orm = tri("ORM", "G", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS, y + 1400)
    return bc, (n, ""), (orm, "")


def _weighted_sum(g, items, weights, x, y):
    """sum_i weights[i] * items[i]; items: (node, output)."""
    acc = None
    for k, ((node, out), w) in enumerate(zip(items, weights)):
        m = g.binop(unreal.MaterialExpressionMultiply, node, out, w, "", x, y + k * 120)
        acc = m if acc is None else g.binop(unreal.MaterialExpressionAdd, acc, "", m, "", x + 200, y + k * 120)
    return acc


def build():
    at = unreal.AssetToolsHelpers.get_asset_tools()
    if unreal.EditorAssetLibrary.does_asset_exist(MAT):
        mat = unreal.load_asset(MAT)
        MEL.delete_all_material_expressions(mat)
    else:
        mat = at.create_asset("M_Landscape_Island", ROOT, unreal.Material, unreal.MaterialFactoryNew())
    g = _G(mat)

    wp = g.node(unreal.MaterialExpressionWorldPosition, -3000, -400)
    world_uv = g.node(unreal.MaterialExpressionComponentMask, -2800, -400, r=True, g=True, b=False, a=False)
    g.link(wp, "", world_uv, "")
    macro = g.scalar("MacroVariation", 0.6, -2000, -400)

    layers = {}
    weights = {}
    for row, layer in enumerate(LAYERS):
        layers[layer] = _rock_triplanar(g, wp, row) if layer == "Rock" else _layer(g, layer, world_uv, macro, row)
        weights[layer] = g.node(unreal.MaterialExpressionLandscapeLayerSample, -1200, row * 700 + 300,
                                parameter_name=layer, preview_weight=1.0 if layer == "Sand" else 0.0)

    # Hangmaske: 1 wo |Flächen-Normal.z| < cos(RockSlopeDeg)
    fn = _face_normal_abs(g, wp, -1900, -900)
    nz = g.node(unreal.MaterialExpressionComponentMask, -1200, -900, r=False, g=False, b=True, a=False)
    g.link(fn, "", nz, "")
    deg = g.scalar("RockSlopeDeg", 40.0, -1600, -1100)
    rad = g.node(unreal.MaterialExpressionMultiply, -1400, -1100, const_b=0.0174533)
    g.link(deg, "", rad, "A")
    cos = g.node(unreal.MaterialExpressionCosine, -1200, -1100, period=6.2831853)
    g.link(rad, "", cos, "")
    diff = g.binop(unreal.MaterialExpressionSubtract, cos, "", nz, "", -1000, -1000)
    sharp = g.node(unreal.MaterialExpressionMultiply, -800, -1000, const_b=12.0)
    g.link(diff, "", sharp, "A")
    bias = g.node(unreal.MaterialExpressionAdd, -650, -1000, const_b=0.5)
    g.link(sharp, "", bias, "A")
    slope = g.node(unreal.MaterialExpressionSaturate, -500, -1000)
    g.link(bias, "", slope, "")
    rock_mask = g.binop(unreal.MaterialExpressionMax, weights["Rock"], "", slope, "", -300, -1000)

    others = [l for l in LAYERS if l != "Rock"]
    w_sum = None
    for k, l in enumerate(others):
        w_sum = weights[l] if w_sum is None else g.binop(unreal.MaterialExpressionAdd, w_sum, "", weights[l], "", -900, -700 + k * 60)
    w_safe = g.node(unreal.MaterialExpressionMax, -700, -700, const_b=0.0001)
    g.link(w_sum, "", w_safe, "A")

    outs = {}
    for ch, idx, prop, x in (("bc", 0, unreal.MaterialProperty.MP_BASE_COLOR, -600),
                             ("n", 1, unreal.MaterialProperty.MP_NORMAL, -600),
                             ("r", 2, unreal.MaterialProperty.MP_ROUGHNESS, -600)):
        def item(l):
            v = layers[l][idx]
            return v if isinstance(v, tuple) else (v, "")
        y0 = {"bc": 0, "n": 1600, "r": 3200}[ch]
        s = _weighted_sum(g, [item(l) for l in others], [weights[l] for l in others], -1000, y0)
        norm = g.binop(unreal.MaterialExpressionDivide, s, "", w_safe, "", x, y0)
        rock_node, rock_out = item("Rock")
        final = g.node(unreal.MaterialExpressionLinearInterpolate, x + 250, y0)
        g.link(norm, "", final, "A")
        g.link(rock_node, rock_out, final, "B")
        g.link(rock_mask, "", final, "Alpha")
        if ch == "n":
            nn = g.node(unreal.MaterialExpressionNormalize, x + 450, y0)
            g.link(final, "", nn, "VectorInput")
            final = nn
        MEL.connect_material_property(final, "", prop)
        outs[ch] = final

    MEL.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(MAT, only_if_is_dirty=False)
    _layer_infos()
    return mat


def _layer_infos():
    les = unreal.get_editor_subsystem(unreal.LandscapeEditorSubsystem)
    folder = ROOT + "/LayerInfo"
    for layer in LAYERS:
        path = "%s/%s_LayerInfo" % (folder, layer)
        info = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else les.create_target_layer_info(layer, folder)
        info.set_editor_property("phys_material", unreal.load_asset("%s/PhysMats/PM_%s" % (ROOT, layer)))
        unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
