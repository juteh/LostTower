# M5b – Gelände & Landscape-Material (Design)

Stand: 16.12.2026 · Grundlage: `Docs/GDD.md` „Welt & Erkundung“, M5a-Graybox (`L_Bay`, `L_Jungle`, `L_Mountain`)

## Absicht

Die drei Außenzonen bekommen echtes Gelände statt Graybox-Blöcken. Ziel ist der realistische Look für die Abgabe; in der Präsentation zählt M5b für „Level Design“ und „Materialien & Shading“. Das Gelände wird **aus der Graybox erzeugt**, damit alle Spielstellen sofort passen; der Nutzer formt danach von Hand nach (seine Entscheidung, 16.12.2026).

## Ziele

- Je ein Landscape in `L_Bay`, `L_Jungle`, `L_Mountain`, dessen Form der Graybox folgt: begehbare Flächen werden Gelände auf gleicher Höhe, Wände/Klippen/Massive werden steile Hänge, dazwischen natürlich geglättet mit leichtem Rauschen abseits der Wege.
- Ein eigenes Material `M_Landscape_Island` (MW Landscape Auto Material nur als Vorlage) mit 6 Layern: Sand, nasser Sand, Waldboden, Gras, Fels, Pfad.
- Layer-Gewichte per Skript vorgemalt (Bucht: Sand/nasser Sand, Dschungel: Waldboden/Gras, Gebirge: Fels/Pfad; Pfad entlang der Graybox-Wege). Der Nutzer kann alles nachmalen.
- Physical Material je Layer (Grundlage für Schritt-Sounds in M5d).
- Echtes Meer in der Bucht (Water-Plugin, `WaterBodyOcean`) statt des `ShallowWater`-Blocks.
- Alle Spielfunktionen aus M5a bleiben intakt.

## Nicht-Ziele

- Vegetation, Felsen, Ruinen, Wrack, Turm-Kulisse, Grass-Output: M5c (Dressing). Graybox-Bäume, -Dickichte, -Ruinen, -Felsblöcke, Wrack und Backdrop bleiben bis dahin stehen.
- Schritt-Sounds, Licht-Feinschliff, Ambience: M5d.
- Meer als Kulisse in Dschungel/Gebirge: M5c (`BP_IslandBackdrop`).
- Turmhalle: Innenraum, kein Landscape.
- Kein C++ geplant (also kein Full Build).

## Anti-Ziele (wäre ein Fehlschlag, auch wenn es technisch läuft)

- Spielstellen schweben oder stecken im Boden; ein Tor, eine Truhe, ein Lagerfeuer oder ein Kampf ist nicht mehr erreichbar.
- Der Held kommt über den Rand der Map oder ins tiefe Wasser (Schwimmen gibt es nicht).
- Das Gelände sieht aus wie geglättete Blöcke mit sichtbaren Stufen – erkennbar Graybox in Grün.
- Deutlicher Framerate-Einbruch gegenüber der Graybox.
- Handarbeit des Nutzers wird bei einem erneuten Skriptlauf überschrieben.

## Ansätze (Gelände formen)

| Ansatz | Was | Abwägung |
|---|---|---|
| **A – aus der Graybox erzeugen (gewählt)** | Skript berechnet Höhenkarte aus den Graybox-Blöcken, glättet sie, schreibt sie per `LandscapeEditorSubsystem.set_heightmap_data` | Spielstellen passen sofort, reproduzierbar; wirkt ohne Nacharbeit weich. Nutzer passt danach an |
| B – Nutzer sculptet selbst | flache Landscapes + Material, Nutzer formt | mehr eigene Level-Design-Arbeit, deutlich mehr Zeit; Spielstellen müssen danach nachgezogen werden |
| C – externes Tool (Gaea/World Machine) | Höhenkarte extern erzeugen, importieren | zusätzliches Tool, trifft Spielstellen nicht von selbst – verworfen |

Gewählt hat der Nutzer A, mit eigener Nacharbeit.

## Festgelegt (Nutzer / GDD)

- Ein Landscape pro Außen-Map, Form nach Graybox (A).
- Eigenes Auto-Material `M_Landscape_Island`; Fels nach Hangneigung automatisch; malbarer Pfad-Layer; Physical Material je Layer.
- Water-Plugin (Ocean) in der Bucht, flaches Wasser, unsichtbare Wand.
- Blocking Volumes an allen Rändern.
- Kostenlose Assets zuerst (Fab), realistischer Megascans-Stil.

## Meine Entscheidungen (korrigierbar)

1. **6 statt 5 Layer:** GDD nennt Sand, nasser Sand, Waldboden, Gras, Fels + Pfad – das sind 6 Mal-Layer. So umgesetzt.
2. **Mischung:** Fels kommt automatisch über die Hangneigung (Schwelle als Parameter, Start ~40°); alle anderen Layer werden per Skript als Weightmap vorgemalt statt rein automatisch nach Höhe. Grund: Biome unterscheiden sich je Map, und Nachmalen bleibt einfach. Nasser Sand: Skript malt einen Streifen an der Wasserlinie.
3. **Texturen (kostenlose Megascans über Fab, Install durch Claude über das Fab-Werkzeug im Editor mit dem angemeldeten Fab-Konto des Nutzers; fehlt die Anmeldung, meldet sich der Nutzer einmal an):**
   - Sand: Beach Sand (vorhanden)
   - nasser Sand: Thai Wet Beach Sand
   - Waldboden: Forest Floor
   - Gras: Wild Grass
   - Fels: Rock Cliff
   - Pfad: Gravel on Soil (passt im Dschungel und im Gebirge)
   Gebirgs-Flächen bekommen Fels + Pfad-Kies; „Mossy Rocky Ground“ nur, falls das kahl wirkt (dann 7. Layer).
4. **Auflösung:** 1 Vertex pro Meter (Scale 100), Landscape deckt die Spielfläche plus ~100 m Rand ab, nicht den Backdrop.
5. **Was aus der Graybox verschwindet:** alle Boden-, Rampen-, Terrassen-, Pfad-, Strand- und Wand-Blöcke, die das Landscape ersetzt (gelöscht aus den Maps; die Graybox-Form steckt im Skript und in git). Rand-Wände (`Bound_*`, `Bound_Sea`) werden zu unsichtbaren Blocking Volumes. Alles andere bleibt bis M5c.
6. **Höhe an Spielstellen:** In einem Radius um Ankunftspunkte, Tore, Lagerfeuer, Truhen, Inschriften, Gegner-Spawns und Kampfarenen bleibt die Höhe exakt und flach; danach werden alle diese Actors per Trace auf den Boden gesetzt.
7. **Meer:** `WaterBodyOcean` ohne Einfluss auf das Landscape (unsere Höhen bleiben), Wasserlinie knapp unter Strandhöhe; unsichtbare Wand an der Stelle, ab der das Wasser tiefer als Knöchelhöhe wird.
8. **Erneutes Erzeugen:** Das Skript schreibt in eine eigene Edit-Layer `Generated`; Handarbeit des Nutzers gehört in eine darüberliegende Edit-Layer `Manual`. Ein neuer Skriptlauf überschreibt nur `Generated`.
9. **Wände bleiben Wände:** Zellen unter ehemaligen Wänden, Klippen, Massiven und Rändern bekommen keine Glättung und kein Rauschen und bleiben steiler als 55° (Charakter läuft bis ~44°). Wo das nicht reicht (z. B. niedrige Ränder an Terrassen), kommen unsichtbare Blocking Volumes an die Stelle der alten Wand. Optionale Schleifen hängen weiter nur an einer Stelle am Hauptpfad.
10. **Quelle für spätere Läufe:** Vor dem Löschen exportiert das Skript die Graybox-Form je Map als Datei (`Tools/Terrain/graybox_<Map>.json`, in git). Der Generator selbst liegt dauerhaft im Repo (`Tools/Terrain/`), nicht im Wegwerf-Arbeitsordner. Spätere Läufe lesen diese Datei; Layout-Änderungen werden dort eingetragen.
11. **Spielstellen nach einem Lauf:** Das Skript setzt Ankunftspunkte, Tore, Lagerfeuer, Truhen, Inschriften und Gegner nur in der Höhe auf den Boden (fertiges Gelände inkl. `Manual`); X/Y bleiben unverändert, Handverschiebungen gehen also nicht verloren.
12. **Fels:** sowohl automatisch über die Hangneigung als auch malbar. Im Material gilt das Maximum aus Hangmaske und gemaltem Fels-Gewicht. Physical Material Fels gilt für gemalten Fels; ungemalte Steilhänge bekommen es über die Fels-Weightmap, die das Skript an Steilhängen mitmalt.

## Prüfung (Definition of Done)

- Alle Ankunftspunkte, Tore, Lagerfeuer, Truhen, Inschriften, Gegner stehen auf dem Boden (Abweichung < 5 cm), nichts steckt im Hang.
- NavMesh neu gebaut; Wege Ankunft → jedes Tor, → jede Truhe, → jedes Lagerfeuer, → Arena existieren; Weglängen höchstens ~15 % länger **und höchstens ~5 % kürzer** als in M5a (deutlich kürzer = Abkürzung durch eine ehemalige Wand).
- Mindestabstand Gegner ↔ Ankunft/Lagerfeuer weiter ≥ 15 m.
- PIE-Rundgang Bucht → Dschungel → Gebirge → Turmhalle und zurück; Kampf startet in jeder Zone; kein Weg über den Rand oder ins tiefe Wasser.
- Framerate im Editor-PIE nicht schlechter als ~80 % der Graybox.
- 72/72 LostTower-Tests grün.
- Screenshots je Map für den Nutzer.

## Dem Umsetzer überlassen

- Glättungsradius, Rauschstärke, Hangschwelle, exakte Landscape-Größe je Map.
- Ob die Höhen direkt aus Mesh-Bounds oder per Line-Trace über die Graybox gesampelt werden.
- Shared-Sampler-Aufbau im Material (6 Layer × 3 Texturen überschreiten 16 Sampler).
- Namen der Physical Materials und Surface Types.
