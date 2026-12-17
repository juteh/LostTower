# Dressing (M5c)

Ersetzt die Graybox-Requisiten (`kind: keep` in `Tools/Terrain/graybox_<Map>.json`) durch echte Meshes.

- `dress_core.py`: reiner Rechenkern (Regeln pro Präfix: Palme, Dschungelrand, Fels, Wrack, Tor, Kulisse). Tests: `"C:/Program Files/Epic Games/UE_5.9/Engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe" -m unittest discover -s Tools/Dressing/tests`
- `dress_editor.py`: setzt die Meshes aufs Landscape (Ordner `Dressing`, Tag `LTDress`, ohne Kollision).

Ablauf im Editor-Python:

```python
import sys; sys.path[:0] = [r'<Projekt>/Tools/Dressing', r'<Projekt>/Tools/Terrain']
import dress_editor; dress_editor.dress_map('L_Bay')
```

- Die Graybox-Requisiten bleiben unsichtbar als Kollision stehen (Ordner `Colliders`). NavMesh und Wege ändern sich dadurch nicht. Wrack-Mast und -Kisten werden gelöscht.
- Erneuter Lauf: Quellen, zu denen schon Meshes existieren, werden übersprungen. Von Hand verschobene oder gelöschte Meshes bleiben also so. Eine Quelle neu setzen: ihre `Dress_<Quelle>_*`-Actors löschen und neu laufen lassen.
- Assets liegen git-ignoriert unter `/Game/_Staging/Imports/Fab/` (Tropical Palm Trees Pack, Lady Fern, Nordic Coastal Cliff, Ancient Temple Stones, Ancient Great Tower, Shipwrecked Boat). Nach einem Neu-Import: Nanite an `Palm_Tree_1..5` einschalten (je ~200k Dreiecke, ohne Nanite +8 ms GPU) und beim Boot-Material `tex_u1_v1` die Diffuse-Textur setzen (`DiffuseColorMap` = `tex_u1_v1_diffuse`, Gewicht 1).
- Namensnennung (CC-BY) im Abspann: Ancient Great Tower (AlexandruJ), Shipwrecked Boat (Arhidrona).
