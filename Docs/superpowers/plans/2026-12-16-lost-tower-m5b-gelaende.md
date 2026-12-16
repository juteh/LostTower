# M5b Gelände & Landscape-Material – Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Die Graybox-Böden und -Wände von `L_Bay`, `L_Jungle`, `L_Mountain` werden durch je ein aus der Graybox erzeugtes Landscape mit dem eigenen Material `M_Landscape_Island` ersetzt; die Bucht bekommt ein echtes Meer.

**Architecture:** Ein Python-Generator im Repo (`Tools/Terrain/`) mit drei Teilen: ein reiner Rechenkern ohne `unreal` (Höhen, Glättung, Weightmaps; mit Engine-Python per `unittest` testbar), ein Export, der die Graybox einer Map als JSON festhält, und ein Editor-Teil, der aus dem JSON das Landscape baut, die Graybox-Blöcke ersetzt und die Spielstellen auf den Boden setzt. Material, Layer-Infos und Physical Materials sind Assets unter `/Game/LostTower/World/Landscape`.

**Tech Stack:** UE 5.9 Editor-Python (`LandscapeEditorSubsystem.create_landscape / set_heightmap_data / set_weightmap_data / create_target_layer_info`), MCP-Toolsets (Material, Fab, NavMesh, SceneCapture, AutomationTest), Water-Plugin (`WaterBodyOcean`), Engine-Python `C:/Program Files/Epic Games/UE_5.9/Engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe` für Unit-Tests (kein numpy – reines Python).

**Spec:** `Docs/superpowers/specs/2026-12-16-lost-tower-m5b-gelaende-design.md`

## Global Constraints

- Kein C++ (kein Full Build). Falls doch nötig: Arbeit stoppen und Nutzer fragen.
- Layer (Namen exakt): `Sand`, `WetSand`, `ForestFloor`, `Grass`, `Rock`, `Path`.
- Fels: automatisch ab Hangneigung (Material-Parameter `RockSlopeDeg`, Start 40) **und** malbar; Material nimmt das Maximum.
- Landscape: 1 Vertex/m (Scale 100,100,100), Location Z = 0, Spielfläche + 100 m Rand; Edit-Layer `Generated` (unten, nur das Skript schreibt) und `Manual` (darüber, leer, gehört dem Nutzer).
- Ein erneuter Lauf schreibt nur `Generated`, setzt Spielstellen nur in Z neu (X/Y bleiben).
- Wände: Zellen unter Wand-Blöcken ohne Glättung/Rauschen, Flanken > 55°; Wände mit Oberkante < 300 cm über dem höchsten Nachbarboden bleiben zusätzlich als unsichtbare Wand stehen.
- Spielstellen (Ankunftspunkte, Tore, Lagerfeuer, Truhen, Inschriften, Arenen, Gegner) innerhalb 400 cm exakt flach auf Graybox-Höhe; `ArenaFloor` komplett flach.
- Fremdinhalt nach `/Game/_Staging/Imports/<Paket>` (Projektkonvention, git-ignoriert); eigene Assets unter `/Game/LostTower/World/Landscape`.
- Mindestabstand Gegner ↔ Ankunft/Lagerfeuer ≥ 1500 cm (wie M5a).
- Weglängen nach dem Umbau: höchstens +15 % und höchstens −5 % gegenüber der Graybox-Baseline.
- Wasser in der Bucht: `WaterBodyOcean`, beeinflusst das Landscape nicht; Held läuft höchstens knöcheltief (≤ 40 cm) und schwimmt nie.
- Framerate PIE ≥ 80 % der Graybox-Baseline derselben Kameraposition.

## Review Focus

- Terrassenkanten ohne Wand-Block (Stufe 0,5–3 m) werden nach dem Glätten begehbare Hänge → Abkürzung. Erwartung: Stufe bleibt > 55° (Task 3 Test `test_step_stays_steep`), Weglängen höchstens −5 % (Task 5/7).
- Held läuft in der Bucht seewärts. Erwartung: unsichtbare Wand spätestens bei 40 cm Wassertiefe, kein Schwimmen (Task 6, PIE-Prüfung).
- Nutzer hat in `Manual` geformt, dann läuft der Generator erneut. Erwartung: `Manual` unverändert, Spielstellen folgen dem fertigen Gelände nur in Z (Task 5 Step „Rerun-Probe“).
- Gegner verfolgt den Helden über einen ehemaligen Wandfuß / Hang. Erwartung: Gegner bleibt auf NavMesh, kein Gegner startet näher als 15 m an Ankunft/Lagerfeuer (Task 5/7 `safety_report`).
- Kamera sieht über den Landscape-Rand hinaus ins Leere. Erwartung: von jeder Spielstelle aus kein sichtbarer Abbruch (100 m Rand + Backdrop; Task 5/7 Screenshots).

---

## Dateien

- Create `Tools/Terrain/terrain_core.py` – reiner Rechenkern (kein `import unreal`).
- Create `Tools/Terrain/tests/test_terrain_core.py` – `unittest`.
- Create `Tools/Terrain/graybox_export.py` – Editor: Graybox einer Map → `Tools/Terrain/graybox_<Map>.json` inkl. Baseline.
- Create `Tools/Terrain/terrain_editor.py` – Editor: JSON → Landscape, Layer, Blöcke ersetzen, Spielstellen setzen.
- Create `Tools/Terrain/terrain_verify.py` – Editor: Weg-, Boden-, Abstands-, FPS-Prüfung, Screenshots.
- Create `Tools/Terrain/README.md` – Ablauf in 10 Zeilen (wie neu erzeugen, was `Manual` ist).
- Create `Tools/Terrain/graybox_L_Bay.json`, `graybox_L_Jungle.json`, `graybox_L_Mountain.json`.
- Assets: `/Game/LostTower/World/Landscape/M_Landscape_Island`, `MF_LandscapeLayer`, `LayerInfo/<Layer>_LayerInfo` (6), `PhysMats/PM_<Layer>` (6).
- Modify `Config/DefaultEngine.ini` – Surface Types.
- Modify Maps `L_Bay`, `L_Jungle`, `L_Mountain`.
- Modify `Docs/GDD.md` (Gestaltung-Zeile: 6 Layer, Generator), `.gitignore` falls `Tools/` ausgeschlossen ist.

Editor-Aufruf der Module: `sys.path` um `<Projekt>/Tools/Terrain` erweitern, `importlib.reload` nach jeder Änderung.

---

### Task 1: Texturen & Physical Materials

**Files:** `Config/DefaultEngine.ini`, `/Game/LostTower/World/Landscape/PhysMats/PM_*`, Fab-Importe nach `/Game/_Staging/Imports/Fab/Megascans/Surfaces/`

**Interfaces:**
- Produces: je Layer drei Texturen `T_<id>_<res>_B`, `_N`, `_ORM` (Megascans-Namensschema wie `Beach_Sand_uinladeo`); Pfadtabelle in `Tools/Terrain/README.md`.
- Produces: `PM_Sand`, `PM_WetSand`, `PM_ForestFloor`, `PM_Grass`, `PM_Rock`, `PM_Path` mit `SurfaceType1..6` = `Sand, WetSand, ForestFloor, Grass, Rock, Path`.

- [ ] **Step 1:** Über `FabToolset` die freigegebenen Listings suchen und installieren (Nutzer hat am 16.12.2026 zugestimmt): Thai Wet Beach Sand, Forest Floor, Wild Grass, Rock Cliff, Gravel on Soil – jeweils die Megascans-Surface-Listings aus `Docs/Assets.md`. Bei fehlender Anmeldung `fab_sign_in` und den Nutzer bitten, sich anzumelden.
- [ ] **Step 2:** Importierte Ordner im Editor (Asset-Rename, damit Referenzen mitwandern) nach `/Game/_Staging/Imports/Fab/Megascans/Surfaces/` verschieben. Prüfen: pro Set existieren `_B`, `_N`, `_ORM`. Leere Fab-Ordner melden statt löschen.
- [ ] **Step 3:** Surface Types in `DefaultEngine.ini` unter `[/Script/Engine.PhysicsSettings]` (`+PhysicalSurfaces=(Type=SurfaceType1,Name="Sand")` … bis 6) und die sechs `PM_*` anlegen.
- [ ] **Step 4:** Prüfen: `unreal.load_asset` auf alle 18 Texturen + 6 PMs ≠ None; `PM_Rock.surface_type == SurfaceType5`.
- [ ] **Step 5:** Commit `feat: landscape surface types and physical materials` (ini + PMs; Texturen liegen git-ignoriert in `_Staging`).

### Task 2: Material `M_Landscape_Island` und Layer-Infos

**Files:** `/Game/LostTower/World/Landscape/MF_LandscapeLayer`, `M_Landscape_Island`, `LayerInfo/*`

**Interfaces:**
- Consumes: Texturen + PMs aus Task 1.
- Produces: Material mit Landscape-Layer-Blend (Weight-Blend) über die 6 Layer; Parameter `RockSlopeDeg` (40), `<Layer>Tiling` (Start 4 m je Kachel), `MacroVariation` (0..1, gegen Kachelmuster); Layer-Infos `<Layer>_LayerInfo` mit `PhysMaterial = PM_<Layer>`.

- [ ] **Step 1:** `MF_LandscapeLayer(B, N, ORM, Tiling) -> BaseColor, Normal, Roughness, AO` (World-Space-UV, zwei Kachelgrößen gemischt per `MacroVariation`); Shared Samplers (`Shared: Wrap`), damit 18 Texturen in 16 Sampler passen.
- [ ] **Step 2:** `M_Landscape_Island`: Layer-Blend der 6 Layer; Fels-Ergebnis = `max(RockWeight, Hangmaske(RockSlopeDeg))` über die Vertex-Normale. MW-Material nur als Vorlage ansehen, nichts davon referenzieren.
- [ ] **Step 3:** 6 Layer-Infos per `create_target_layer_info(<Layer>, "/Game/LostTower/World/Landscape/LayerInfo")`, PhysMaterial setzen, speichern.
- [ ] **Step 4:** Prüfen: Material kompiliert ohne Fehler (MaterialToolset Compile-Output); `retrieve_target_layer_names_from_material` liefert genau die 6 Namen.
- [ ] **Step 5:** Commit `feat: M_Landscape_Island with six layers`.

### Task 3: Rechenkern `terrain_core.py` (TDD)

**Files:** `Tools/Terrain/terrain_core.py`, `Tools/Terrain/tests/test_terrain_core.py`

**Interfaces (Produces):**
- `Box = dict(name:str, kind:str, center:(x,y,z), half:(x,y,z), rot:(pitch,yaw,roll))` – Kinds: `ground`, `path`, `wall`, `bound`, `sea`, `keep`.
- `classify(label:str) -> str` – Präfix-Tabelle unten; unbekannt → `ValueError(label)`.
- `top_z(box, x, y) -> float | None` – Strahl von oben auf die gedrehte Box (Slab-Methode).
- `Grid = dict(origin:(x,y), cell:100, nx:int, ny:int, h:list[float], kind:list[str])` (Zeilen-major, `i = y*nx + x`).
- `make_grid(boxes, anchors, margin_cm=10000) -> Grid` – `nx, ny` = `63*k+1`.
- `rasterize(grid, boxes) -> None` – Boden = max `top_z` der ground/path-Boxen; Wand/Bound = max `top_z` der wall/bound-Boxen (überschreibt Boden); `sea`-Zellen = Box-Oberkante − 30; Rest `outside`.
- `fill_outside(grid, edge_z:float, iterations=400) -> None` – Laplace-Relaxation der `outside`-Zellen, Kartenrand fest auf `edge_z`.
- `smooth(grid, locks:list[(x,y,r)], radius_cells=4, max_diff_cm=60) -> None` – bilateral: nur Nachbarn mit |Δh| ≤ `max_diff_cm`; Wand/Bound und gelockte Zellen unverändert.
- `add_noise(grid, locks, paths_mask, seed:int) -> None` – Boden ±30 cm (Wellenlänge 8 m) außerhalb Locks/Pfad; `outside` ±150 cm (20 m); Wandoberkanten nur nach oben bis +300 cm (15 m). Deterministisch per `seed`.
- `slope_deg(grid, i) -> float`.
- `paint_weights(grid, biome:str, water_z:float|None, seed:int) -> dict[str, list[int]]` – 0..255, Summe je Zelle 255.

Präfix-Tabelle für `classify`:

| Kind | Präfixe |
|---|---|
| path | `GatePath`, `Path`, `Ramp`, `Ledge_Ramp` |
| ground | `Beach`, `Ledge`, `ArenaFloor`, `JungleGround`, `StartArea`, `Terrace`, `Plateau`, `EliteLedge`, `ViewLedge` |
| wall | `Cliff_`, `Massif_`, `Rim_`, `EliteLedge_Rim`, `ViewLedge_Rim` |
| bound | `Bound_` |
| sea | `ShallowWater` |
| keep | `Backdrop_`, `Boulder`, `Gate_`, `JungleEdge_`, `Palm`, `Wreck_`, `Ruin`, `Thicket`, `Tree`, `ViewRuin_`, `TowerBase` |

Längster passender Präfix gewinnt (`EliteLedge_Rim` vor `EliteLedge`, `Ledge_Ramp` vor `Ledge`).

Weight-Regeln `paint_weights`: `Rock` = 255 bei Wand/Bound oder `slope_deg > 40`; `Path` = 255 auf `path`-Zellen, 1 m weiche Kante. Sonst Basis je Biom – `bay`: `Sand`, `WetSand` wo `h < water_z + 40`; `jungle`: `ForestFloor`, `Grass` auf `ArenaFloor`-Zellen + ~20 % Rauschflecken; `mountain`: `Rock` mit ~30 % `Path`-Kiesflecken.

- [ ] **Step 1: Failing tests** in `test_terrain_core.py`:
  - `test_classify`: `classify("EliteLedge_Rim3")=="wall"`, `classify("EliteLedge2")=="ground"`, `classify("Ledge_Ramp")=="path"`, `classify("Foo")` → `ValueError`.
  - `test_top_z_flat_and_pitched`: flache Box center z=0 half z=50 → `top_z==50`; um 20° geneigte Box (Länge 1000) → `top_z` steigt linear, Mitte = 50/cos(20°)±1; außerhalb → `None`.
  - `test_grid_resolution`: `(nx-1) % 63 == 0` und `(ny-1) % 63 == 0`.
  - `test_step_stays_steep`: Boden 0 cm und 200 cm direkt nebeneinander, nach `smooth` ist `slope_deg` an der Kante > 55.
  - `test_ramp_smooths`: Rampe 0→200 cm über 10 m bleibt unter 15° und monoton.
  - `test_locks_flat`: Zellen innerhalb eines Locks behalten exakt die Rasterhöhe nach `smooth` und `add_noise`.
  - `test_wall_untouched`: Wandzellen nach `smooth` unverändert, nach `add_noise` ≥ Original.
  - `test_noise_deterministic`: gleicher `seed` → gleiche Höhen.
  - `test_weights_sum`: alle Zellen Summe 255; Bay-Zelle unter `water_z+40` hat `WetSand` > 0; Wandzelle `Rock`==255.
- [ ] **Step 2:** Run `"<EnginePython>" -m unittest discover -s Tools/Terrain/tests -v` → FAIL (Modul fehlt).
- [ ] **Step 3:** `terrain_core.py` implementieren.
- [ ] **Step 4:** Tests → alle PASS. Laufzeit des ganzen Kerns auf einem 316×316-Grid < 30 s (sonst Glättung vereinfachen).
- [ ] **Step 5:** Commit `feat: terrain generator core with tests`.

### Task 4: Graybox-Export und Baseline

**Files:** `Tools/Terrain/graybox_export.py`, `Tools/Terrain/terrain_verify.py`, `Tools/Terrain/graybox_<Map>.json` (3)

**Interfaces:**
- Consumes: `classify` (Task 3).
- Produces: `export_map(map_name:str) -> str` (Pfad der JSON). JSON: `{"map", "biome", "water_z", "boxes":[Box], "anchors":[{"name","cls","x","y","z","ground_offset","lock_r":400}], "baseline":{"paths":{"A->B":cm}, "fps":float, "camera":[x,y,z,pitch,yaw]}}`. `biome`: `L_Bay`→`bay`, `L_Jungle`→`jungle`, `L_Mountain`→`mountain`; `water_z` = Oberkante `ShallowWater` (Bay) sonst `null`.
- Produces in `terrain_verify.py`: `anchor_actors(world) -> list[Actor]` (Klassen `PlayerStart`, `LTZoneGate`, `LTCampfire`, `LTChest`, `LTInscription`, `LTBattleArena`, Klassenname enthält `OverworldEnemy`); `path_report(world, anchors) -> dict[str,float]` (jeder `PlayerStart` → jeder andere Anchor, NavMesh-Weglänge, `-1` = unerreichbar); `safety_report(world) -> list[str]` (Verstöße < 1500 cm); `grounding_report(world, landscape) -> list[str]` (Abweichung > 5 cm); `measure_fps(seconds=5) -> float` (PIE, feste Kamera); `screenshots(map_name) -> list[str]` (je Ankunftspunkt und Arena nach `Saved/Terrain/`).

- [ ] **Step 1:** `export_map` schreiben: Box-Geometrie aus `StaticMeshComponent`-Local-Bounds × Transform (Pivot-unabhängig); `ground_offset` = Anchor-Z − `top_z` des Bodens darunter.
- [ ] **Step 2:** Für alle drei Maps exportieren, inkl. Baseline (Pfade, FPS in PIE). Prüfen: kein `ValueError` aus `classify`; jede Map hat ≥ 1 `PlayerStart`, ≥ 1 Tor; alle Baseline-Pfade > 0.
- [ ] **Step 3:** Commit `feat: graybox export with path and fps baseline` (Skripte + 3 JSON).

### Task 5: Landscape-Generator, erste Map `L_Bay` (ohne Meer)

**Files:** `Tools/Terrain/terrain_editor.py`, `Tools/Terrain/README.md`, Map `L_Bay`

**Interfaces:**
- Consumes: Task 2 (Material, Layer-Infos), Task 3 (Kern), Task 4 (JSON, Verify).
- Produces: `build_map(map_name:str, seed:int=1) -> Landscape`. Ablauf: Map laden → JSON lesen → Grid rechnen (`rasterize`, `fill_outside(edge_z)` mit Bay `water_z−400`, Jungle/Mountain = höchste Wandoberkante, `smooth`, `add_noise`) → Landscape suchen (Label `Terrain_<Map>`) oder anlegen → `Generated` schreiben (Höhen + 6 Weightmaps) → `Manual` anlegen falls fehlend, nie schreiben → Graybox-Blöcke der Kinds `ground/path/wall/sea` löschen, `bound` + niedrige Wände (< 300 cm) unsichtbar machen (`hidden in game`, Profil `InvisibleWall`, Outliner-Ordner `Bounds`) → Anchors in Z auf Boden + `ground_offset` → NavMesh neu bauen → speichern.
- Weiterer Lauf auf einer schon umgebauten Map: Blöcke fehlen bereits, JSON ist die Quelle; Schritt „Blöcke ersetzen“ überspringt fehlende.

- [ ] **Step 1:** `build_map("L_Bay")` implementieren und ausführen.
- [ ] **Step 2: Prüfen** mit `terrain_verify`: `grounding_report` leer; `safety_report` leer; `path_report` je Pfad im Band [−5 %, +15 %] zur Baseline, keiner `-1`; Probe-Trace auf eine Sand-Zelle liefert `PM_Sand`.
- [ ] **Step 3: Rerun-Probe:** in `Manual` per `set_heightmap_data` einen 2-m-Hügel abseits der Spielstellen setzen, `build_map` erneut, prüfen: `Manual` unverändert (`get_heightmap_data` vorher/nachher gleich), Anchors stehen weiter auf dem Boden. Hügel danach wieder aus `Manual` entfernen.
- [ ] **Step 4:** PIE-Rundgang Bucht: Start am Wrack, Kampf starten, Tor zum Dschungel. Screenshots; Kamerablick von jedem Ankunftspunkt ohne sichtbaren Landscape-Rand.
- [ ] **Step 5:** README schreiben. Commit `feat: generated landscape for L_Bay`.

### Task 6: Meer in der Bucht

**Files:** Map `L_Bay`

- [ ] **Step 1:** `WaterBodyOcean` (mit `WaterZone`) auf `water_z`; Landscape-Beeinflussung aus (Water Brush deaktiviert / `bAffectsLandscape` false), Küstenlinie entlang der Grenze Sand ↔ `sea`-Zellen.
- [ ] **Step 2:** Unsichtbare Wand (wie `bound`) dort, wo die Wassertiefe 40 cm überschreitet, falls `Bound_Sea` nicht schon davor liegt.
- [ ] **Step 3: PIE:** Held läuft an drei Stellen seewärts bis zur Wand – `CharacterMovement.MovementMode` bleibt `Walking`, Wassertiefe an der Wand ≤ 40 cm. `ShallowWater` existiert nicht mehr.
- [ ] **Step 4:** FPS-Messung Bucht ≥ 80 % Baseline. Commit `feat: ocean in L_Bay`.

### Task 7: `L_Jungle` und `L_Mountain`

**Files:** Maps `L_Jungle`, `L_Mountain`

- [ ] **Step 1:** `build_map("L_Jungle")`, Prüfungen wie Task 5 Step 2; Dickicht-Abkürzungen (Props) bleiben die einzigen Abkürzungen.
- [ ] **Step 2:** `build_map("L_Mountain")`, Prüfungen wie Task 5 Step 2; Rim-Wände (niedrig) als unsichtbare Wände vorhanden, Elite-Vorsprung nur über seinen Zugang erreichbar.
- [ ] **Step 3:** Screenshots beider Maps; FPS ≥ 80 % Baseline.
- [ ] **Step 4:** Commit je Map: `feat: generated landscape for L_Jungle`, `feat: generated landscape for L_Mountain`.

### Task 8: Gesamtdurchlauf & Doku

**Files:** `Docs/GDD.md`

- [ ] **Step 1:** PIE Bucht → Dschungel → Gebirge → Turmhalle und zurück; je Zone ein Kampf; Rückreise-Ankunft korrekt; Log ohne neue Fehler.
- [ ] **Step 2:** `StartsWith:LostTower` nach `DiscoverTests` → 72/72.
- [ ] **Step 3:** GDD „Gestaltung“: 6 Layer, Generator unter `Tools/Terrain`, `Manual`-Ebene zum Nachformen; Grass-Output → M5c.
- [ ] **Step 4:** Commit `docs: M5b terrain in GDD`.
