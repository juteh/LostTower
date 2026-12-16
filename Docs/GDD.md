# Lost Tower – Game Design Document

Stand: 16.12.2026 (Welt-Design) · Abgabe Modul: 19.01.2027

## Pitch

Du strandest auf einer Insel, nur mit der Kleidung am Körper. In der Mitte ein Berg, darauf ein alter Turm – deine Intuition sagt dir, dass seine Spitze dein Ziel ist. Rundenbasiertes JRPG (Vorbilder: Final Fantasy, Legend of Dragoon, Grandia) mit einem Einzelhelden, der sich vom Niemand zum unbesiegbaren Kampfmagier hochlevelt. **Power-Fantasy.**

- Setting: High-Fantasy-Mittelalter
- Spielzeit-Ziel: mindestens 30 Minuten (großzügig geplant, Kürzung nach fester Reihenfolge, siehe Welt)
- Machbarer, vollständiger Kern hat Vorrang vor vielen halben Features

## Rahmen

| Thema | Entscheidung |
|---|---|
| Team | Solo |
| Technik | C++ und Blueprints gemischt, je nach Aufgabe. Daten in Data Tables / Data Assets |
| Assets | Fab / Quixel Megascans (kostenlos), Engine-Inhalte |
| Versionierung | Git + Git LFS auf GitHub |
| Ordner | `/Game/LostTower/{Core, Characters, Combat, Items, UI, Maps, VFX, Audio}`; Fab-/Megascans-Importe in eigenen Ordnern |
| Namenskonvention | `BP_`, `WBP_`, `M_`, `MI_`, `NS_`, `DT_`, `DA_`, `MS_`, `SM_`, `SK_`, `ABP_`, `BT_`, `BB_`, `LS_` |
| Multiplayer | Nicht umgesetzt; Erklärung in Projektdoku (optional Mini-Beispiel: 2 Clients in der Welt) |

## Welt & Erkundung

- **Kamera:** Third-Person
- **Bewegung:** Laufen, Sprinten, Interagieren. Kein Springen/Klettern
- **Struktur (festgelegt 16.12.2026):** vier eigene Maps, linear, Insel ist nicht maßstabsgetreu, sondern bühnenhaft komponiert
  - `L_Bay` – **Bucht** (~9 Min.): Sandsichel, links/rechts Klippen, vorne Meer (Water-Plugin, flaches Wasser, unsichtbare Wand), hinten Dschungelrand mit einem Tor. Schiffswrack als Intro-Schauplatz
  - `L_Jungle` – **Dschungel** (~9 Min.): Tropenbäume, Farne, Lianen, Ruinen
  - `L_Mountain` – **Gebirge** (~9 Min.): kahler Fels, Geröll, Nebel, kühler. Endet auf einem Plateau mit begehbarem Turmsockel und Tor
  - `L_TowerHall` – **Turmhalle** (~3 Min.): Vorraum mit Lagerfeuer + Inschrift, dann Boss
  - Kein Nadelwald (gestrichen, ein Asset-Set weniger)
- **Spielzeit-Ziel:** mindestens 30 Min. – bewusst großzügig geplant, gekürzt wird nach fester Reihenfolge (s. u.)
- **Graybox-Stand (16.12.2026, geschätzt aus NavMesh-Weglängen bei 6 m/s plus Kämpfe, Truhen, Lesen):** Bucht ~7–8 Min. (Wrack → Tor 147 m), Dschungel ~14 Min. (408 m), Gebirge ~14 Min. (401 m), Turmhalle ~5 Min. (75 m + Boss) → gesamt ~40 Min. Echte Messung beim ersten vollständigen Durchspielen; liegt sie deutlich über dem Ziel, wird nach der Kürzungsreihenfolge gekürzt
- **Übergänge:** sichtbares Tor (Ruinensäulen, Höhle) → Trigger-Volume → Abblende → `OpenLevel` → Ankunft am benannten Ankunftspunkt (z. B. `FromBay`) + Einblendung des Zonennamens. In beide Richtungen begehbar (Rückweg für übersehene Items); Ausnahme: Turmhalle ist Einbahnstraße (Tor fällt zu, Boss-Intro). Vor jedem Tor ein Lagerfeuer
- **Weltzustand über Maps hinweg:** besiegte Gegner / geöffnete Truhen bleiben bis zur nächsten Rast, auch nach Map-Wechsel. IDs tragen den Map-Namen als Präfix
- **Aufbau je Zone:** Hauptpfad + 1–2 optionale Schleifen (Nebenpfad mit Truhe, Elite oder Aussichtspunkt), die nur an einer Stelle am Hauptpfad hängen
- **Kürzungsreihenfolge:** Berg-Schleifen → Dschungel-Schleifen → einzelne Gegnergruppen am Hauptpfad
- **Inhalt pro Zone (Startwert, wird beim Balancing angepasst):**

  | Zone | Gegnergruppen | Truhen | Inschriften | Lagerfeuer |
  |---|---|---|---|---|
  | Bucht | 3–4 (schwach, Tutorial) | 2–3 | 2 | 2 (Wrack, Dschungeltor) |
  | Dschungel | 6–7 + 1 optionaler Elite | 3–4 | 2–3 | 2 |
  | Gebirge | 6–7 + 1 optionaler Elite | 3–4 | 2–3 | 2 |
  | Turmhalle | Boss | – | 1 | 1 |

- **Kampfarena:** eine feste Arena-Fläche pro Außen-Map (Lichtung/Plateau abseits des Pfads), die Turmhalle ist selbst die Arena
- **Turm als Wegweiser:** aus jeder Außenzone sichtbar; Sichtachsen und Lichtungen werden auf ihn ausgerichtet. Fernkulisse über ein gemeinsames `BP_IslandBackdrop` (grobe Berg-Meshes, Baumkarten-Wald, Turm-Mesh mit Aura, in Nebel/Höhendunst)
- **Stil:** realistisch (Megascans/Fab); „Stil“ heißt Komposition statt Maßstab
- **Gestaltung:** pro Außen-Map ein Landscape mit **einem eigenen** Auto-Landscape-Material `M_Landscape_Island` (6 Layer Sand, nasser Sand, Waldboden, Gras, Fels, Pfad; Fels triplanar, automatisch ab 40° Hang und zusätzlich malbar; nasser Sand als Streifen am Wasser; Physical Material je Layer für Schritt-Sounds; Grass-Output erst in M5c). MW Landscape Auto Material nur als Vorlage. Das Gelände erzeugt der Generator unter `Tools/Terrain` aus der Graybox (Edit-Layer `Generated`); von Hand nachgeformt wird auf der Edit-Layer `Manual`, die ein erneuter Lauf nicht anfasst. **Ein** PCG-Graph entlang des Pfad-Splines mit Biom-Parameter (Dschungel/Berg). Megascans handplatziert an Schlüsselstellen, Nanite-Foliage
- **Architektur:** ein einziges modulares Steinruinen-Kit für alles Gebaute (Tore, Inschriftensteine, Arena-Ränder, Ruinen, Turmsockel, Turmhalle) – die verschwundene Kultur, die den Turm baute
- **Wasser:** Water-Plugin (Ocean) in der Bucht; in den anderen Maps Meer nur als Fernkulisse (Fläche mit einfachem Wassermaterial)
- **Licht:** Außen überall feste Tageszeit (goldener Nachmittag), Gebirge zusätzlich Nebel, kühles Post Process, Wind – wird geändert, falls es nicht wirkt. Innen dunkle Fackelhalle mit Lumen
- **Technik pro Map:** NavMesh, Blocking Volumes an allen Rändern, Ambience + Musik pro Zone (Meer → Dschungelvögel → Wind)
- **Testwiese:** `L_Island` bleibt für Mechanik-Tests; die vier Zonen-Maps werden neu angelegt
- **Vorgehen:** erst alle vier Maps als durchspielbare Graybox (Gelände-Form, Pfad, Gegner, Lagerfeuer, Truhen, Arenen, Übergänge), danach Assets/Materialien
- **Assets:** kostenlos zuerst (Kandidaten in `Docs/Assets.md`), Kauf erlaubt, wenn es Zeit spart. Gegner-Assets und MetaHuman-Held werden separat geplant
- **Interaktables:**
  - **Schatztruhen** – feste Belohnungen für Erkundung
  - **Lagerfeuer** – heilen, speichern (SaveGame), setzen besiegte Gegner zurück
  - **Inschriften / Steine** – Erzählung über Textbox-Widget (keine sprechenden NPCs, keine Dialogverzweigung)
- **Niederlage:** Neustart am letzten Lagerfeuer

## Gegner in der Welt (Behavior Tree)

- Sichtbar platziert, keine Zufallskämpfe
- Patrouille zwischen Wegpunkten → Spieler wahrgenommen (AI Perception) → Verfolgung → Aufgeben bei großem Abstand, Rückkehr
- Berührung startet Kampf
- Nach Kampf kurze Unverwundbarkeit
- Besiegte Gegner bleiben weg bis zur Rast am Lagerfeuer

## Kampfsystem

- **Arena:** im selben Level (Arena-Fläche pro Biom bzw. am Kampfort), Übergang per Sequencer-Kamerafahrt + Überblendung
- **Beteiligte:** 1 Held vs. 1–3 Gegner
- **Zugreihenfolge:** geschwindigkeitsbasiert (CTB-Stil), Zugleiste im HUD
- **Aktionen:** Angriff · Technik · Item · Verteidigen · Flucht (beim Boss gesperrt)
- **Elemente:** Feuer, Eis, Blitz. Pro Gegnertyp Schwäche (×2) und ggf. Resistenz
- **Gegner-KI:** gewichtet zufällige Aktionswahl (z. B. 70 % Angriff, 30 % Spezial)
- **Sieg:** EP + Drops

### Gegner (Plan, abhängig von Fab-Assets mit Animationen)

| Zone | Gegner | Schwäche | Resistenz |
|---|---|---|---|
| 1 | Riesenkrabbe | Blitz | – |
| 1 | Dschungel-Goblin | Feuer | – |
| 2 | Wolf | Feuer | – |
| 2 | Skelettkrieger | Blitz | Eis |
| Boss | Golem (Turmwächter), Alternative falls kein Asset | wechselt in Phase 2 | – |

**Golem-Boss:** 2 Phasen. Unter 50 % HP: Wut, neue Element-Schwäche, aufgeladener Angriff mit einer Runde Vorwarnung (Verteidigen lohnt sich).

## Charakter & Fortschritt

- **Held:** MetaHuman, Animationen per Retargeting (Third-Person-Template / Fab)
- **Stats:** Level, EP, HP, MP, Stärke (phys. Schaden), Magie (Zauberschaden), Verteidigung, Geschwindigkeit (Zugreihenfolge)
- **Max-Level:** 10, Wertezuwachs per Curve Table
- **Techniken:** keine Klassen; feste Techniken bei bestimmten Levels – Schwerttechniken und Zauber, alle kosten MP. Highlight: Gruppenzauber Stufe 2 (~Level 7) vor dem Boss
- **Ausrüstung:** 5 Slots – Waffe, Schild, Helm, Rüstung, Accessoire. Waffe + Schild sichtbar (Socket-Meshes), Rest nur Werte. 2–3 Stufen pro Slot, ca. 12–15 Teile (Data Table)
- **Verbrauchsitems:** Heiltrank, Manatrank, Wiederbelebungsfeder (automatische Rettung bei Tod)
- **Wirtschaft:** kein Gold, kein Händler – Beute aus Truhen und Drops

## UI

- **Erkundungs-HUD:** HP/MP, Interaktionshinweis
- **Kampf-HUD:** Aktionsmenü, Zielauswahl, Zugleiste, HP/MP, Schadenszahlen
- **Pausenmenü:** Status · Ausrüstung · Items · Techniken · System (Speichern/Beenden)
- **Textbox:** Inschriften, Gedanken des Helden
- **Eingabe:** Maus/Tastatur (Gamepad = Zusatz)

## Inszenierung

- **Sequencer:** (1) Intro: Schiffbruch, Aufwachen am Strand, Schwenk zum Turm · (2) wiederverwendbarer Kampfbeginn · (3) Boss-Intro · Abspann: „Fortsetzung folgt“-Bildschirm
- **Niagara:** Feuer-/Eis-/Blitzzauber (selbst gebaut), Treffer-Funken, Level-Up, Lagerfeuer, Truhen-Glow, Turm-Aura
- **MetaSounds:** Pflicht: Schritte (Zufallsvariation + Untergrund Sand/Gras/Stein), Lagerfeuer-Knistern (prozedural). Bonus: geschichtete Zauber-Sounds, Ambience Meer/Wind höhenabhängig
- **Musik:** lizenzfreie Tracks, Crossfade Erkundung ↔ Kampf

## Performance

- Ziel: 60 FPS @ 1080p auf dem Entwicklungsrechner
- Nanite für Megascans, PCG-Dichte kalibrieren
- Vorher/Nachher-Dokumentation mit Unreal Insights, `stat unit`, `stat gpu`

## Abgabe / Portfolio

1. Gepackter Windows-Build auf itch.io
2. Trailer (1–2 Min.) per Movie Render Queue
3. Projektseite: Zuordnung Curriculum-Thema → Umsetzung, inkl. Multiplayer-Erklärung und Performance-Analyse (Grundlage der Präsentation)

## Curriculum-Abdeckung

| Thema | Umsetzung |
|---|---|
| Setup, Projektstruktur, Level Design | Ordnerstruktur, Git, vier Zonen-Maps (Bucht, Dschungel, Gebirge, Turmhalle) mit Übergängen |
| Asset-Import & Verwaltung | Fab-/Megascans-Import, Namenskonvention |
| Quixel Megascans | Handplatzierte Schlüsselstellen, Felsen, Ruinen |
| PCG Volumes | Vegetation/Felsen auf Landscape und entlang Pfad-Spline |
| Materialien & Shading | Landscape-Material, Material Instances, Turm-Aura, Element-Effekte |
| Lighting außen/innen | Außen feste Tageszeit, Turmhalle mit Fackeln/Lumen |
| Game Mechanics (Blueprints) | Kampf, Inventar, Truhen, Lagerfeuer, Speichern |
| Character Animation & MetaHuman | MetaHuman-Held, Retargeting, Kampfanimationen |
| NPCs & Behaviour Trees | Gegner-Patrouille/Verfolgung, Kampf-KI |
| Sequencer | Intro, Kampfbeginn, Boss-Intro, Trailer |
| UI & HUD | Erkundungs-HUD, Kampf-HUD, Pausenmenü, Textbox |
| Niagara | Zauber, Treffer, Level-Up, Lagerfeuer |
| MetaSounds | Schritte, Lagerfeuer, Ambience |
| Performance & Profiling | Insights-Analyse mit Vorher/Nachher |
| Multiplayer | Konzept-Erklärung (optional Mini-Demo) |

## Zeitplan

Abwesend: Wochenende 12./13.12., Weihnachten (24.–26.12.), Silvester/Neujahr. Akademie-Urlaub 21.12.–01.01. (Arbeit optional).

| Zeitraum | Ziel |
|---|---|
| 10.–11.12. | ✅ Git-Setup, Ordnerstruktur, Graybox-Level, Third-Person-Held |
| 14.–18.12. | ✅ **Meilenstein 1 – Kampf-Prototyp:** Kontakt → Arena → Zugreihenfolge → Angriff/Verteidigen → Sieg → EP/Level-Up *(erledigt am 10.12.2026)* |
| 21.–30.12. (optional) | ✅ Techniken & Elemente, Items, Flucht *(erledigt am 10.12.2026)* · ✅ Inventar/Ausrüstung, Pausenmenü *(erledigt am 11.12.2026)* · ✅ Behavior Tree in der Welt *(erledigt am 11.12.2026)* |
| 02.–09.01. | Welt: Landscape, PCG, Megascans, Licht, MetaHuman, Gegner-Assets · ✅ Lagerfeuer/Speichern *(erledigt am 11.12.2026)* · ✅ Truhen, Inschriften, Interaktionshinweis *(erledigt am 14.12.2026)* |
| 10.–15.01. | ✅ Boss-Mechanik: Golem mit Aufladen, Wut & Schwächenwechsel, Graybox *(erledigt am 14.12.2026)* · Sequencer, Niagara, MetaSounds, Performance-Analyse |
| 16.–19.01. | Build, Trailer, Projektseite, Puffer |

## Später (nur wenn Zeit bleibt)

Gamepad-Steuerung · Erstschlag von hinten · Skill-Baum · Status-Effekte (Gift, Schlaf) · Händler-NPC + Gold · Turmspitze als weiteres Level · Multiplayer-Mini-Demo
