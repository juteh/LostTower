# Gelände-Generator (M5b)

Erzeugt die Landscapes von `L_Bay`, `L_Jungle`, `L_Mountain` aus der Graybox-Form in `graybox_<Map>.json`.

**Neu erzeugen** (im Editor, Python-Konsole oder MCP):

```python
import sys; sys.path.insert(0, r"<Projekt>/Tools/Terrain")
import terrain_editor; terrain_editor.build_map("L_Bay")
```

- Das Skript schreibt nur die Edit-Layer **Generated**. Eigene Formen gehören in die Ebene **Manual** (darüber) – die bleibt bei jedem Lauf unverändert. Gemalte Layer ebenfalls in Manual malen.
- Spielstellen (Ankunftspunkte, Tore, Lagerfeuer, Truhen, Inschriften, Gegner, Arena) werden nach jedem Lauf nur in der Höhe auf das fertige Gelände gesetzt; seitliche Verschiebungen bleiben.
- Layout ändern: Box in der JSON anpassen (`kind`: ground, path, wall, bound, sea, keep), dann neu erzeugen. Ein vorhandenes Landscape behält Lage und Größe, die Ebene `Manual` bleibt erhalten. Reicht die Graybox über das Landscape hinaus, bricht der Lauf mit einer Meldung ab; nur dann muss das Landscape neu angelegt werden (Manual-Formung geht dabei verloren).
- Material neu bauen: `exec(open(r"<Projekt>/Tools/Terrain/build_landscape_material.py").read()); build()`.
- Tests des Rechenkerns (ohne Editor): `"<UE>/Engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe" -m unittest discover -s Tools/Terrain/tests`.
- Prüfen: `terrain_verify.grounding_report`, `safety_report`, `compare_paths(baseline, path_report(world))`.

Texturen (Megascans, 4K, git-ignoriert unter `/Game/_Staging/Imports/Fab/Megascans/Surfaces/`): Sand `Beach_Sand_uinladeo`, WetSand `Thai_Wet_Beach_Sand_teikafuk`, ForestFloor `Forest_Floor_ubyjceikw`, Grass `Wild_Grass_pjwgW0`, Rock `Rock_Cliff_xccibbi`, Path `Gravel_on_Soil_okosdmp0`.
