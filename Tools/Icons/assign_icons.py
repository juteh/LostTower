"""Setzt die Menü-Icons (Shiny Loot Icons) in DT_Items, DT_Equipment und DT_Techniques.

Im Editor ausführen (Python), nachdem die Row-Structs das Feld `Icon` haben.
Wiederholbar: überschreibt nur die hier gelisteten Zeilen. Zuordnung frei änderbar.
"""
import json

import unreal

# Aus Shiny Loot Icons (Fab, 256x256) hierher verschoben.
ICON_DIR = "/Game/LostTower/UI/Icons"

ICONS = {
    "/Game/LostTower/Items/Data/DT_Items": {
        "Potion": "HealthPotion",
        "Ether": "ManaPotion",
        "Feather": "PhoenixFeather",
    },
    "/Game/LostTower/Items/Data/DT_Equipment": {
        "Driftwood": "Club",
        "BronzeSword": "ShortSword",
        "RuneBlade": "RunicBlade",
        "WoodenShield": "WoodenShield",
        "BronzeShield": "HeaterShield",
        "TowerShield": "TowerShield",
        "LeatherCap": "LeatherCap",
        "BronzeHelm": "SpartanHelm",
        "ClothVest": "ClothTunic",
        "LeatherArmor": "LeatherVest",
        "ScaleMail": "ScaleMail",
        "ShellAmulet": "ShellPendant",
        "FeatherRing": "FeatherCharm",
        "MageRing": "RuneSealRing",
    },
    "/Game/LostTower/Combat/Data/DT_Techniques": {
        "Fireball": "FireOrb",
        "PowerStrike": "LongSword",
        "IceShard": "IceShard",
        "Thunderbolt": "StormOrb",
        "Whirlwind": "AirEssence",
        "FireStorm": "HeartOfFire",
        "ThunderStorm": "StormRune",
    },
}


def icon_path(name):
    return f"{ICON_DIR}/SLI_Icon_{name}_256.SLI_Icon_{name}_256"


def missing_icons():
    return [n for rows in ICONS.values() for n in rows.values()
            if not unreal.EditorAssetLibrary.does_asset_exist(icon_path(n).split(".")[0])]


def assign():
    """Tabelle als JSON exportieren, Icon je Zeile setzen, zurückschreiben und speichern."""
    report = {}
    for table_path, rows in ICONS.items():
        table = unreal.load_asset(table_path)
        data = json.loads(unreal.DataTableFunctionLibrary.export_data_table_to_json_string(table))
        for row in data:
            if row["Name"] in rows:
                row["Icon"] = icon_path(rows[row["Name"]])
        ok = unreal.DataTableFunctionLibrary.fill_data_table_from_json_string(table, json.dumps(data))
        saved = unreal.EditorAssetLibrary.save_asset(table_path, only_if_is_dirty=False)
        report[table_path.rsplit("/", 1)[-1]] = (ok, saved)
    return report
