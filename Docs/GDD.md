# Lost Tower – Game Design Document

Stand: 10.12.2026 · Abgabe Modul: 19.01.2027

## Pitch

Du strandest auf einer Insel, nur mit der Kleidung am Körper. In der Mitte ein Berg, darauf ein alter Turm – deine Intuition sagt dir, dass seine Spitze dein Ziel ist. Rundenbasiertes JRPG (Vorbilder: Final Fantasy, Legend of Dragoon, Grandia) mit einem Einzelhelden, der sich vom Niemand zum unbesiegbaren Kampfmagier hochlevelt. **Power-Fantasy.**

- Setting: High-Fantasy-Mittelalter
- Spielzeit-Ziel: 20–30 Minuten (Ziel, keine Pflicht)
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
- **Struktur:** Schlauch-Level, die Insel mit Turm als Kulisse
  - **Zone 1:** Strand → tropischer Dschungel (Palmen, Farne, Ruinen)
  - **Zone 2:** Bergpfad → Nadelwald, Felsen, Nebel, kälter mit der Höhe
  - **Turmhalle (innen):** Bosskampf
- **Gestaltung:** Landscape + PCG (Vegetation/Felsen entlang Spline-Pfad), Megascans handplatziert an Schlüsselstellen
- **Licht:** Außen feste Tageszeit (goldener Nachmittag), innen dunkle Fackelhalle mit Lumen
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
| Setup, Projektstruktur, Level Design | Ordnerstruktur, Git, Schlauch-Level mit 2 Zonen + Turmhalle |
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
