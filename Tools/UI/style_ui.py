"""Klassischer JRPG-Fensterstil (Final Fantasy / Legend of Dragoon / Grandia) fuer alle Menues.

Jedes Fenster ist ein Paar verschachtelter Borders:
    <Name>Window  (blaue Platte, T_UI_WindowPlate, dunkel getoent)
      <Name>Frame (goldener Rahmen, T_UI_WindowFrame, Innenabstand)
        Inhalt
Knoepfe sind ohne Hintergrund und zeigen beim Hovern einen hellblauen Balken.
Texte sind weiss mit Schatten, Titel golden.

Idempotent: ein zweiter Lauf wickelt nichts doppelt ein, sondern setzt nur die Stile neu.
Aufruf im Editor:  exec(open(r"<Projekt>/Tools/UI/style_ui.py").read()); run()
"""

import unreal

FRAMES = "/Game/LostTower/UI/Frames/"
UI = "/Game/LostTower/UI/"

PLATE_TINT = unreal.LinearColor(0.22, 0.30, 0.78, 0.94)
HOVER_TINT = unreal.LinearColor(0.55, 0.85, 1.0, 0.55)
PRESS_TINT = unreal.LinearColor(0.80, 0.95, 1.0, 0.75)
TEXT_COLOR = unreal.LinearColor(0.95, 0.95, 0.92, 1.0)
TITLE_COLOR = unreal.LinearColor(1.0, 0.78, 0.32, 1.0)
SHADOW_COLOR = unreal.LinearColor(0.0, 0.0, 0.05, 0.85)

# Textur ist 512x256; gezeichnet wird mit halber Groesse, damit der Rahmen ~15 px dick ist.
IMAGE_SIZE = unreal.Vector2D(200, 100)
FRAME_MARGIN = unreal.Margin(0.09, 0.18, 0.09, 0.18)
PLATE_MARGIN = unreal.Margin(0.08, 0.16, 0.08, 0.16)

FONT_SIZES = {"DefendButtonLabel": 22, "HintText": 26}
LEFT_ALIGNED_LISTS = {"ActionMenu", "TabBox", "TargetList"}

TITLES = {"TitleText", "VictoryTitle", "DefeatTitle", "TargetTitle", "ZoneNameText", "LevelUpText"}

# Widget-Blueprint -> (Fenster aus bestehenden Widgets, Innenabstand im Rahmen)
WINDOWS = {
    "HUD/WBP_BattleHUD": {
        "HeroBox": ("Hero", unreal.Margin(40, 30, 40, 30)),
        "TurnBarText": ("TurnBar", unreal.Margin(40, 26, 40, 26)),
        "ActionMenu": ("Action", unreal.Margin(30, 28, 30, 28)),
        "TargetMenu": ("Target", unreal.Margin(30, 28, 30, 28)),
        "VictoryPanel": ("Victory", unreal.Margin(64, 44, 64, 44)),
        "DefeatPanel": ("Defeat", unreal.Margin(64, 44, 64, 44)),
    },
    "HUD/WBP_ExplorationHUD": {
        "HintPanel": ("Hint", unreal.Margin(40, 26, 40, 26)),
        "TextBoxPanel": ("TextBox", unreal.Margin(48, 34, 48, 30)),
        "ZoneNamePanel": ("ZoneName", unreal.Margin(60, 30, 60, 30)),
    },
    # Wie in FF: Befehlsliste und Inhalt sind zwei getrennte Fenster; Backdrop bleibt unsichtbar.
    "Menus/WBP_PauseMenu": {
        "TabBox": ("Tab", unreal.Margin(30, 32, 30, 32)),
        "ContentBox": ("Content", unreal.Margin(48, 40, 48, 40)),
    },
}

# Im Graph per SetVisibility geschaltete Widgets, die jetzt in einem Fenster liegen:
# der Schalter muss das ganze Fenster treffen, sonst bleibt ein leerer Rahmen stehen.
VISIBILITY_RETARGET = {
    "HUD/WBP_BattleHUD": {"ActionMenu": "ActionWindow", "TargetMenu": "TargetWindow", "TurnBarText": "TurnBarWindow"},
}

ALL_BPS = ["HUD/WBP_BattleHUD", "HUD/WBP_ExplorationHUD", "Menus/WBP_PauseMenu",
           "Menus/WBP_MenuEntry", "Menus/WBP_ChoiceButton", "Menus/WBP_TargetButton"]


def _subsystem():
    return unreal.get_editor_subsystem(unreal.WidgetBlueprintEditorSubsystem)


def bp_path(rel):
    name = rel.split("/")[-1]
    return f"{UI}{rel}.{name}"


def find_widget(rel, name):
    return unreal.find_object(None, f"{bp_path(rel)}:WidgetTree.{name}")


def box_brush(texture, margin, tint):
    b = unreal.SlateBrush()
    b.set_editor_property("resource_object", unreal.load_asset(FRAMES + texture))
    b.set_editor_property("image_size", IMAGE_SIZE)
    b.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX)
    b.set_editor_property("margin", margin)
    b.set_editor_property("tint_color", unreal.SlateColor(tint))
    return b


def empty_brush():
    b = unreal.SlateBrush()
    b.set_editor_property("draw_as", unreal.SlateBrushDrawType.NO_DRAW_TYPE)
    return b


def style_border(border, brush, padding):
    border.set_editor_property("background", brush)
    border.set_editor_property("brush_color", unreal.LinearColor(1, 1, 1, 1))
    border.set_editor_property("padding", padding)
    # Der Designer liest den Abstand aus dem BorderSlot des Inhalts, nicht aus Border.Padding.
    content = border.get_content()
    if content is not None and isinstance(content.get_editor_property("slot"), unreal.BorderSlot):
        content.get_editor_property("slot").set_padding(padding)


def wrap(rel, widget, new_name):
    """Wickelt widget in eine Border und benennt sie; gibt die neue Border zurueck."""
    s = _subsystem()
    wbp = unreal.load_asset(bp_path(rel))
    infos = s.wrap_widgets(wbp, [widget], unreal.Border)
    wrapper = infos[0].widget
    info = s.rename_widget(wbp, wrapper, new_name)
    return info.widget


def build_window(rel, target_name, base, padding):
    """Platte + Rahmen um target. Bestehende Borders werden selbst zur Platte."""
    window = find_widget(rel, base + "Window")
    frame = find_widget(rel, base + "Frame")
    target = find_widget(rel, target_name)
    if window is None:
        if isinstance(target, unreal.Border):
            # Die Border bleibt (C++ BindWidget / Graph schalten sie), ihr Inhalt bekommt den Rahmen.
            window = target
            if frame is None:
                frame = wrap(rel, target.get_content(), base + "Frame")
        else:
            frame = wrap(rel, target, base + "Frame")
            window = wrap(rel, frame, base + "Window")
    if window is not target and target.get_editor_property("visibility") != unreal.SlateVisibility.VISIBLE:
        # Startzustand (z. B. eingeklappt) gehoert ans Fenster, das der Graph jetzt schaltet;
        # sonst blendet der Graph nur das Fenster ein und der Inhalt bleibt unsichtbar.
        window.set_editor_property("visibility", target.get_editor_property("visibility"))
        target.set_editor_property("visibility", unreal.SlateVisibility.VISIBLE)
    style_border(window, box_brush("T_UI_WindowPlate", PLATE_MARGIN, PLATE_TINT), unreal.Margin(0, 0, 0, 0))
    style_border(frame,box_brush("T_UI_WindowFrame", FRAME_MARGIN, unreal.LinearColor(1, 1, 1, 1)), padding)


def style_text(text):
    color = TITLE_COLOR if text.get_name() in TITLES else TEXT_COLOR
    text.set_editor_property("color_and_opacity", unreal.SlateColor(color))
    text.set_editor_property("shadow_offset", unreal.Vector2D(2, 2))
    text.set_editor_property("shadow_color_and_opacity", SHADOW_COLOR)
    if text.get_name() in FONT_SIZES:
        font = text.get_editor_property("font")
        font.set_editor_property("size", FONT_SIZES[text.get_name()])
        text.set_editor_property("font", font)


def style_button(button):
    style = button.get_editor_property("widget_style")
    style.set_editor_property("normal", empty_brush())
    style.set_editor_property("hovered", box_brush("T_UI_WindowPlate", PLATE_MARGIN, HOVER_TINT))
    style.set_editor_property("pressed", box_brush("T_UI_WindowPlate", PLATE_MARGIN, PRESS_TINT))
    style.set_editor_property("disabled", empty_brush())
    style.set_editor_property("normal_padding", unreal.Margin(14, 6, 14, 6))
    style.set_editor_property("pressed_padding", unreal.Margin(14, 7, 14, 5))
    button.set_editor_property("widget_style", style)
    button.set_editor_property("background_color", unreal.LinearColor(1, 1, 1, 1))
    # Befehlslisten linksbuendig wie in FF; Einzelknoepfe (Weiter, Neu starten) bleiben mittig.
    parent = button.get_parent()
    content = button.get_content()
    if parent is not None and parent.get_name() in LEFT_ALIGNED_LISTS and content is not None:
        content.get_editor_property("slot").set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_LEFT)
        parent_slot = button.get_editor_property("slot")
        if isinstance(parent_slot, unreal.VerticalBoxSlot):
            parent_slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)


def pause_layout():
    """Pausenmenue: unsichtbarer Backdrop, Fenster-Abstand, Befehlsfenster nur so hoch wie noetig."""
    rel = "Menus/WBP_PauseMenu"
    old_frame = find_widget(rel, "PauseFrame")  # aus einem frueheren Stand: ein Fenster um alles
    if old_frame is not None:
        _subsystem().replace_widget_with_child(unreal.load_asset(bp_path(rel)), old_frame)
    backdrop = find_widget(rel, "Backdrop")
    style_border(backdrop, empty_brush(), unreal.Margin(0, 0, 0, 0))
    tab_slot = find_widget(rel, "TabWindow").get_editor_property("slot")
    tab_slot.set_padding(unreal.Margin(0, 0, 24, 0))
    tab_slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_TOP)
    content_slot = find_widget(rel, "ContentWindow").get_editor_property("slot")
    content_slot.set_size(unreal.SlateChildSize(1.0, unreal.SlateSizeRule.FILL))
    content_slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_FILL)


def tree_widgets(rel):
    wbp = unreal.load_asset(bp_path(rel))
    return [i.widget for i in _subsystem().get_widgets(wbp).widgets]


def run():
    s = _subsystem()
    report = []
    for rel, windows in WINDOWS.items():
        for target, (base, padding) in windows.items():
            build_window(rel, target, base, padding)
    pause_layout()
    for rel in ALL_BPS:
        n_text = n_button = 0
        for w in tree_widgets(rel):
            if isinstance(w, unreal.TextBlock):
                style_text(w); n_text += 1
            elif isinstance(w, unreal.Button):
                style_button(w); n_button += 1
        wbp = unreal.load_asset(bp_path(rel))
        wbp.modify()
        ok = s.compile_widget_blueprint(wbp)
        unreal.EditorAssetLibrary.save_asset(bp_path(rel).split(".")[0])
        report.append(f"{rel}: {n_text} Texte, {n_button} Knoepfe, compile={ok}")
    return report
