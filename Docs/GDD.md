# Lost Tower – Game Design Document

Stand: 17.12.2026 · Abgabe: 19.01.2027 · Diese Datei ist die einzige gültige Fassung des GDD.

## Überblick

Lost Tower ist ein rundenbasiertes Fantasy-JRPG mit einem Einzelhelden, der sich auf einer Insel vom gestrandeten Niemand zum unbesiegbaren Charakter hochlevelt. Ziel ist die Spitze eines alten Turms in der Inselmitte. Abschlussprojekt der Weiterbildung „Unreal Engine – Game Development“.

**Pitch:** Du strandest auf einer Insel. Das Einzige, was du besitzt, ist deine Kleidung am Körper. Du siehst einen großen Wald und einen Berg in der Mitte, darauf einen alten, großen Turm. Du weißt nicht, wieso, aber deine Intuition sagt dir, dass die Spitze des Turms dein Ziel ist. Du beginnst deine Reise …

**Lore** Das Spiel enthält Steintafeln und andere Interaktionen, die die Geschichte erklären. 
Einst war die Insel "Malluc" ein Pilgerort für jeden angehenden Zauberer. Jeder, der sich von sich was hielt als Magier ist auf die Insel gereißt, um sich den Prüfungen der alten Magu "Misfer" zu stellen. Wer sie bestand war ein angesehender Zauberer seines Faches und hat durch die Prüfung besondere Kräfte erlangt. Jeder sollte gewarnt sein, es reicht nur ein Fuß auf die Insel zu setzen damit die Prüfung beginnt. Unwissenheit schützt nicht. Obwohl niemand wirklich Misfer kannte außer durch alte Sagen und Geschichten, war ihre Macht unbestritten. Ihre ganze Insel kann sie formen und eigene Wesen erschaffen. Die Tiere auf der Insel sind von ihrer Magie mutiert und können z.T. selbst Magie wirken, was sonst kein Tier auf der Welt kann. Auch wenn Misfer sich aus dem weltlichen Geschehen heraushält, wurde sie von vielen als Bedrohung angesehen. Mit der Zeit erlaubte manche Herrscher nicht mehr die Insel zu betreten und mit dem technologischen Fortschritt wurden immer mehr Magier ersetzt. Die Insel geriet in Vergessenheit obwohl ihre Existenz nie verloren ging.

Steintafe l: "Jeder der Malluc betritt beginnt die Prüfung von Magu Misfer. Suche deine Antworten auf dem Weg zur Mitte der Insel. Misfer wartet"
Spieler: "Na toll! Als hätte ich es nicht schon schwer genug. Auf diese Prüfung kann ich gerne verzichten."

Steintafel 2: "Misfer sieht alles. Dein Urteil erwartet dich."
Spieler: "Ich brauche kein Urteil. Nur ein Schiff um hier wegzukommen!"

Steintafel 3: "Misfer ändert alles. Stelle dich Mutig den Gefahren."
Spieler: "Diese Gefahren.. meint sie die Wesen auf dieser Insel?"

Steintafel 4: "Misfer denkt an dich. Jede Hürde in deiner Prüfung ist nur für dich gedacht."
Spieler: "Misfer.. ob die noch lebt?... Die Insel wirkt seit vielen Jahren sehr verlassen aus."

| Merkmal | Festlegung |
|---|---|
| Genre | Rundenbasiertes JRPG, Power-Fantasy |
| Vorbilder | Final Fantasy, Legend of Dragoon, Grandia |
| Setting | High-Fantasy-Mittelalter, tropische Insel mit Bergturm |
| Perspektive | Third-Person (Erkundung), Arena-Kamera (Kampf) |
| Spielzeit | mindestens 30 Minuten (großzügig geplant, gekürzt wird nach fester Reihenfolge, siehe Welt) |
| Plattform | Windows-PC, Maus und Tastatur (Gamepad optional) |
| Engine | Unreal Engine 5.9 |
| Zielgruppe | Spieler klassischer JRPGs; Prüfer und Portfolio-Betrachter |

**Leitlinie:** Ein machbarer, vollständiger Kern hat Vorrang vor vielen halben Features. Jedes Feature soll ein Thema des Curriculums sichtbar abdecken.

## Rahmen und Produktion

Das Projekt entsteht solo in rund sechs Wochen (10.12.2026 bis 19.01.2027). Systeme mit viel Logik stehen in C++, Inhalte und Verknüpfungen in Blueprints, Werte in Data Tables und Curve Tables.

| Thema | Entscheidung |
|---|---|
| Team | Solo |
| Technik | C++ und Blueprints gemischt, je nach Aufgabe |
| Daten | Data Tables (Gegner, Techniken, Items, Ausrüstung), Curve Table (Wachstum) |
| Assets | Fab / Quixel Megascans (kostenlos zuerst, Kauf erlaubt, wenn es Zeit spart; Kandidaten in `Docs/Assets.md`), Engine-Inhalte |
| Asset-Ablage | Fab-Importe liegen git-ignoriert unter `/Game/_Staging/Imports/Fab/` (bewusste Entscheidung, auch für genutzte Texturen und Meshes) |
| Versionierung | Git + Git LFS auf GitHub |
| Tests | Automation Tests in C++ (Kategorie „LostTower“), Python-Unit-Tests für die Werkzeuge unter `Tools/` |
| Werkzeuge | `Tools/Terrain` (Gelände-Generator), `Tools/Dressing` (Graybox-Requisiten → echte Meshes) |
| Ordner | `/Game/LostTower/{AI, Characters, Combat, Core, Input, Items, Maps, UI, World}`; Importe in eigenen Ordnern |
| Namenskonvention | `BP_`, `WBP_`, `M_`, `MI_`, `NS_`, `DT_`, `DA_`, `CT_`, `MS_`, `SM_`, `SK_`, `ABP_`, `BT_`, `BB_`, `IA_`, `IMC_`, `LS_` |
| Multiplayer | Nicht umgesetzt; Konzept-Erklärung in der Projektdoku (optional Mini-Demo mit 2 Clients) |

## Spielablauf

Der Spieler erkundet die Insel, kämpft gegen sichtbare Gegner, wird stärker und sichert den Fortschritt an Lagerfeuern. Die Schleife wiederholt sich pro Zone, bis der Held die Turmhalle erreicht und den Golem besiegt.

**Kern-Spielschleife:** Erkunden → Kämpfen → Stärker werden (EP, Level, Beute) → Rasten am Lagerfeuer (heilen, speichern) → weiter erkunden. Jeder Kampf macht stärker, jede Rast sichert den Fortschritt.

Eine Niederlage kostet nur den Fortschritt seit der letzten Rast: Neustart am letzten Lagerfeuer mit dem dort gespeicherten Stand.

**Ablauf einer Partie:** Intro (Schiffbruch, Aufwachen am Strand, Schwenk zum Turm) → Bucht → Dschungel → Gebirge → Turmhalle mit Bosskampf → Abspann „Fortsetzung folgt“.

## Welt und Leveldesign

Vier eigene Maps, linear. Die Insel ist nicht maßstabsgetreu, sondern bühnenhaft komponiert; „Stil“ heißt Komposition statt Maßstab. Der Turm ist aus jeder Außenzone als Ziel sichtbar.

| Map | Umgebung | Gegner | Stimmung | Zeit |
|---|---|---|---|---|
| `L_Bay` – Bucht | Sandsichel, links/rechts Klippen, vorne Meer (Water-Plugin, flaches Wasser, unsichtbare Wand), hinten Dschungelrand mit Tor; Schiffswrack als Intro-Schauplatz | Riesenkrabbe, Dschungel-Goblin (schwach, Tutorial) | warm, offen, goldener Nachmittag | ~9 Min. |
| `L_Jungle` – Dschungel | Tropenbäume, Farne, Lianen, Ruinen | Riesenkrabbe, Dschungel-Goblin | warm, dicht | ~9 Min. |
| `L_Mountain` – Gebirge | kahler Fels, Geröll, Nebel; endet auf einem Plateau mit begehbarem Turmsockel und Tor | Wolf, Skelettkrieger | kühler, enger, Nebel mit der Höhe | ~9 Min. |
| `L_TowerHall` – Turmhalle | Vorraum mit Lagerfeuer und Inschrift, dann Bosshalle mit Fackeln | Golem (Boss) | dunkel, Fackellicht mit Lumen | ~3 Min. |

- **Graybox-Messung (16.12.2026,** NavMesh-Weglängen bei 6 m/s plus Kämpfe, Truhen, Lesen): Bucht ~7–8 Min. (Wrack → Tor 147 m), Dschungel ~14 Min. (408 m), Gebirge ~14 Min. (401 m), Turmhalle ~5 Min. (75 m + Boss) → gesamt ~40 Min. Echte Messung beim ersten vollständigen Durchspielen.
- **Kürzungsreihenfolge:** Berg-Schleifen → Dschungel-Schleifen → einzelne Gegnergruppen am Hauptpfad.
- **Aufbau je Zone:** Hauptpfad + 1–2 optionale Schleifen (Nebenpfad mit Truhe, Elite oder Aussichtspunkt), die nur an einer Stelle am Hauptpfad hängen.
- **Übergänge:** sichtbares Tor (Ruinensäulen, Höhle) → Trigger-Volume → Abblende → `OpenLevel` → Ankunft am benannten Ankunftspunkt (z. B. `FromBay`) + Einblendung des Zonennamens. In beide Richtungen begehbar (Rückweg für übersehene Items); die Turmhalle ist eine Einbahnstraße (Tor fällt zu, Boss-Intro). Vor jedem Tor ein Lagerfeuer.
- **Weltzustand über Maps hinweg:** Besiegte Gegner und geöffnete Truhen bleiben bis zur nächsten Rast, auch nach Map-Wechsel. IDs tragen den Map-Namen als Präfix.
- **Kampfarena:** eine feste Arena-Fläche pro Außen-Map (Lichtung/Plateau abseits des Pfads); die Turmhalle ist selbst die Arena. Der Kampf lädt kein neues Level.
- **Inhalt pro Zone** (Startwert, wird beim Balancing angepasst):

  | Zone | Gegnergruppen | Truhen | Inschriften | Lagerfeuer |
  |---|---|---|---|---|
  | Bucht | 3–4 (schwach, Tutorial) | 2–3 | 2 | 2 (Wrack, Dschungeltor) |
  | Dschungel | 6–7 + 1 optionaler Elite | 3–4 | 2–3 | 2 |
  | Gebirge | 6–7 + 1 optionaler Elite | 3–4 | 2–3 | 2 |
  | Turmhalle | Boss | – | 1 | 1 |

- **Gelände:** pro Außen-Map ein Landscape mit dem gemeinsamen Auto-Material `M_Landscape_Island`: 6 Layer (Sand, nasser Sand, Waldboden, Gras, Fels, Pfad); Fels triplanar, automatisch ab 40° Hang und zusätzlich malbar; nasser Sand als Streifen am Wasser; Physical Material je Layer für Schritt-Sounds. Das Gelände erzeugt `Tools/Terrain` aus der Graybox (Edit-Layer `Generated`); von Hand nachgeformt und gemalt wird auf der Edit-Layer `Manual`, die ein erneuter Lauf nicht anfasst.
- **Dressing:** `Tools/Dressing` ersetzt Graybox-Requisiten durch echte Meshes (Palmen, Farne, Felsen, Wrack, Tor, Kulisse). Die Graybox-Blöcke bleiben unsichtbar als Kollision, damit NavMesh und Wege stabil bleiben. Von Hand verschobene Meshes übersteht ein erneuter Lauf.
- **Vegetation und Felsen:** zusätzlich **ein** PCG-Graph entlang des Pfad-Splines mit Biom-Parameter (Dschungel/Berg); Grass-Output auf dem Gras-Layer; Megascans handplatziert an Schlüsselstellen, Nanite-Foliage.
- **Architektur:** ein einziges modulares Steinruinen-Kit für alles Gebaute (Tore, Inschriftensteine, Arena-Ränder, Ruinen, Turmsockel, Turmhalle) – die verschwundene Kultur, die den Turm baute.
- **Fernkulisse:** gemeinsames `BP_IslandBackdrop` (grobe Berg-Meshes, Baumkarten-Wald, Turm-Mesh mit Aura, Meer in Dschungel/Gebirge, in Nebel/Höhendunst). Sichtachsen und Lichtungen zeigen auf den Turm.
- **Wasser:** Water-Plugin (Ocean) in der Bucht; in den anderen Maps Meer nur als Fernkulisse.
- **Licht:** außen feste Tageszeit (goldener Nachmittag), Gebirge zusätzlich Nebel, kühles Post Process, Wind; innen dunkle Fackelhalle mit Lumen. Wird geändert, falls es nicht wirkt.
- **Technik pro Map:** NavMesh, Blocking Volumes an allen Rändern, Ambience + Musik pro Zone (Meer → Dschungelvögel → Wind).
- **Testwiese:** `L_Island` bleibt für Mechanik-Tests.

## Erkundung und Interaktion

Der Held läuft, sprintet und interagiert mit **E**; Springen und Klettern gibt es nicht. Ein Hinweis unten im HUD zeigt, was E beim nächsten Objekt tut.

| Taste | Aktion |
|---|---|
| WASD / Maus | Laufen, Kamera |
| E | Interagieren, Textbox weiterblättern |
| Tab | Pausenmenü |

| Objekt | Hinweis | Wirkung | Gespeichert |
|---|---|---|---|
| Schatztruhe | E – Öffnen | Deckel klappt auf, feste Beute ins Inventar, Fundtext „Gefunden: …“; einmalig | Ja, geöffnete Truhen |
| Lagerfeuer | E – Rasten | HP/MP voll, besiegte Gegner kehren zurück, Spielstand wird geschrieben | Ja, Held + Welt |
| Inschrift / Stein | E – Lesen | Textseiten in der Textbox, E blättert; Held steht still | Nein |

**Speichern:** nur am Lagerfeuer (ein Slot). Gespeichert werden Level, EP, HP/MP, Inventar, Ausrüstung, Karte, Lagerfeuer, besiegte Gegner und geöffnete Truhen.

**Niederlage:** Neustart am letzten Lagerfeuer mit dem dort gespeicherten Stand. Was danach passiert ist (EP, Beute, geöffnete Truhen, besiegte Gegner), geht verloren. Ohne Spielstand startet das Level frisch.

**Erzählung:** keine sprechenden NPCs, keine Dialogverzweigung. Die Geschichte entsteht aus Inschriften, Gedanken des Helden in der Textbox und den Sequencer-Szenen.

## Gegner in der Welt

Gegner stehen sichtbar in der Welt, es gibt keine Zufallskämpfe. Ein Behavior Tree mit AI Perception steuert Patrouille, Verfolgung und Rückkehr; eine Berührung startet den Kampf. Gegner jagen nur in ihrem Revier und kehren dann heim.

| Wert | Standard |
|---|---|
| Sichtweite / Sicht verlieren | 1200 cm / 1500 cm, Sichtkegel 70° |
| Aufgeben (Abstand zum Helden) | 1600 cm |
| Leine (Abstand zum Startpunkt) | 2000 cm |
| Wartezeit am Wegpunkt | 2 s |
| Unverwundbarkeit nach Kampf | 3 s |

- Während eines Kampfes pausieren alle Weltgegner.
- Nach einer Flucht kehrt der Gegner heim; nach einem Sieg verschwindet er bis zur nächsten Rast.
- Werte sind pro Gegner im Editor einstellbar (`LTOverworldEnemyComponent`).

## Kampfsystem

Kämpfe sind rundenbasiert: ein Held gegen ein bis drei Gegner in einer Arena im selben Level. Die Geschwindigkeit bestimmt die Zugreihenfolge, eine Zugleiste im HUD zeigt die nächsten Züge.

**Ablauf:** Berührung in der Welt → Kamera-Überblendung in die Arena (0,5 s) → Züge nach Geschwindigkeit (CTB-Stil) → Sieg (EP, Drops, ggf. Level-Up) oder Niederlage (Neustart am Lagerfeuer) → zurück in die Welt mit 3 s Unverwundbarkeit.

| Aktion | Wirkung |
|---|---|
| Angriff | Physischer Schaden auf ein Ziel |
| Technik | Schwerttechnik oder Zauber, kostet MP, ggf. Element und Flächenwirkung |
| Item | Heiltrank, Manatrank; Feder wirkt automatisch bei Tod |
| Verteidigen | Halbiert erlittenen Schaden bis zum nächsten eigenen Zug |
| Flucht | Chance nach Geschwindigkeit; beim Boss gesperrt |

**Formeln** (Zufallsfaktor 0,9–1,1, Mindestschaden 1, Verteidigen halbiert):

- **Physischer Schaden** = (2 × Stärke − Verteidigung) × Zufall
- **Technik-Schaden** = (2 × Angriffswert × Power − Verteidigung) × Zufall × Element-Faktor (Angriffswert = Stärke bei Schwerttechniken, Magie bei Zaubern)
- **Fluchtchance** = 0,5 + 0,05 × (Tempo des Helden − höchstes Gegner-Tempo), begrenzt auf 20–95 %

**Elemente:** Feuer, Eis, Blitz. Schwäche ×2, Resistenz ×0,5, sonst ×1.

**Gegner-KI im Kampf:** gewichtet zufällige Aktionswahl, z. B. 70 % Angriff, 30 % Spezial.

| Gegner | Zone | HP | Stärke | Vert. | Tempo | EP | Schwäche | Resistenz | Stand |
|---|---|---|---|---|---|---|---|---|---|
| Riesenkrabbe | Bucht/Dschungel | 18 | 7 | 3 | 6 | 8 | Blitz | – | umgesetzt |
| Dschungel-Goblin | Bucht/Dschungel | 14 | 6 | 2 | 12 | 7 | Feuer | – | umgesetzt |
| Wolf | Gebirge | – | – | – | – | – | Feuer | – | geplant |
| Skelettkrieger | Gebirge | – | – | – | – | – | Blitz | Eis | geplant |
| Golem (Boss) | Turmhalle | – | – | – | – | – | wechselt in Phase 2 | – | Mechanik umgesetzt (Graybox) |

**Golem-Boss:** zwei Phasen. Unter 50 % HP gerät er in Wut, erhält eine neue Element-Schwäche und lädt einen starken Angriff mit einer Runde Vorwarnung auf – Verteidigen lohnt sich. Flucht ist gesperrt. Falls kein passendes Golem-Asset verfügbar ist, wird ein alternativer Boss gewählt.

## Charakter und Fortschritt

Der Held ist ein einzelner Charakter ohne Klasse, der bis Level 10 wächst und feste Techniken freischaltet. Werte steigen per Curve Table; Ausrüstung und Items kommen nur aus Truhen und Drops – es gibt weder Gold noch Händler.

**Held:** MetaHuman (geplant), Animationen per Retargeting aus dem Third-Person-Template bzw. Fab. Waffe und Schild sind sichtbar (Socket-Meshes), übrige Ausrüstung wirkt nur auf Werte.

**Werte:** Level, EP, HP, MP, Stärke (physischer Schaden), Magie (Zauberschaden), Verteidigung, Geschwindigkeit (Zugreihenfolge).

### Wachstum pro Level (`CT_HeroGrowth`)

| Level | EP gesamt | Max-HP | Max-MP | Stärke | Magie | Vert. | Tempo |
|---|---|---|---|---|---|---|---|
| 1 | 0 | 40 | 10 | 8 | 6 | 4 | 10 |
| 2 | 20 | 52 | 13 | 10 | 8 | 5 | 11 |
| 3 | 50 | 65 | 16 | 12 | 10 | 6 | 11 |
| 4 | 100 | 79 | 20 | 14 | 12 | 8 | 12 |
| 5 | 170 | 94 | 24 | 16 | 14 | 9 | 13 |
| 6 | 260 | 110 | 28 | 18 | 17 | 11 | 13 |
| 7 | 380 | 127 | 33 | 21 | 20 | 12 | 14 |
| 8 | 530 | 145 | 38 | 24 | 23 | 14 | 15 |
| 9 | 720 | 164 | 43 | 27 | 26 | 16 | 15 |
| 10 | 950 | 184 | 50 | 30 | 30 | 18 | 16 |

## Skills

Der Spieler bekommt für jedes Level Skillpunkte.
Um Magie zu lernen, muss der Spieler MAgiesteine finden z.B. "Magiestein: Feuerball"
Diese Steine müssen an einem Schrein abgegeben werden. So wird der Zauber erlernbar.
Das gleiche gilt für Techniken.
Skills und MAgie können Abhägikeiten haben, damit sie benutzbar und erlernbar ist.
Bestimmte Techniken können nur für bestimmte Waffentypen benutzt werden z.B. "Schwerer Schlag" nur mit stumpfen Waffen.
Mehrere Waffen können mit dem gleichen Skill funktionieren wenn sie den gleichen Typ haben.
Manche Skills, sind nur erlernbar, wenn andere Skills bereits erlernt worden sind z.B. "Feuer Doppelschlag" ist nur erlernbar, wenn vorher "Doppelschlag" und "Feuerball" gelern worden ist.

### Techniken (`DT_Technique`)

| Waffentyp | Technik | Element | Power | MP | Ziel | Voraussetzung | Beschreibung |
|---|---|---|---|---|---|---|---|
| Schnitt | Doppelschlag | Physisch | 2 * 0,75 | 3 | zwei zufällige Gegner | Keine | Schlägt zwei mal zufällig zu. 0,75 Stärke pro Schlag |
| Schnitt | Feuer Doppelschlag | Physisch/Feuer | 2 * 0,85 | 5 | zwei zufällige Gegner | Keine | Schlägt zwei mal zufällig mit Feuer und Physisch zu. 0,85 Stärke pro Schlag |
| Stumpf | Schwerer Schlag | Physisch | 1,3 | 3 | ein Gegner | Keine | Füge einem Gegner 1,3 Schaden zu |

### Magie (`DT_Magic`)

| Technik | Element | Power | MP | Ziel | Voraussetzung | Beschreibung |
|---|---|---|---|---|---|---|
| Feuerball | Feuer | 1,5 | 3 | ein Gegner | Keine | Füge 1,5 Feuerschaden an einem Gegner zu
| Frostnova | Eis | 0,5 | 3 | alle Gegner | Keine | Treffe alle Gegner mit 0,5 Stärke

## Ausrüstung

### Waffen (`DT_Weapons`)

| Name | Typ | Element | Stärke | Beschreibung |
|---|---|---|---|---|
| Treibholz | Stumpf | Physisch | 1 | Besser als gar nichts |
| Altes Schwert | Schnitt | Physisch | 2 | Wie lange das hier schon liegt? |

### Helme (`DT_Helmets`)

| Name | Schutz Physisch | Schutz Magisch | Beschreibung |
|---|---|---|---|
| Alte Fellmütze | 1 | 0 | Muffig und stinkt |
| Zerbeulter Helm | 3 | 2 | Diese Beulen wurden eindeutig durch Gewalt verursacht |
| Verzauberter Hut | 4 | 5 | Unscheinbar aber die Verzaberungen sind spürbar |
| Mafers Stinrreif | 10 | 10 | "Mafer" in der Innenseite eingraviert. Was für eine Austrahlung.. |

### Rüstungen (`DT_Armours`)

| Name | Schutz Physisch | Schutz Magisch | Beschreibung |
|---|---|---|---|
| Zerlumpte Weste | 1 | 0 | Hat schon mal bessere Tage gesehen |
| Lederrüstung | 5 | 3 | Überaschend gutem Zustand |


### Accessoires (`DT_Accessoires`)

| Name | Effekt | Beschreibung |
|---|---|---|
| Lebensamulett | +20 HP | Erhalte 20 HP. Der Rubin funkelt |
| Magierring | +4 Magie +10 MP | Solche Ringe kenne ich nur aus alten Geschichten |

### Items (`DT_Items`)

| Item | Wirkung |
|---|---|
| Kleiner Heiltrank | +30 HP |
| Kleiner Manatrank | +15 MP |
| Heiltrank | +60 HP |
| Manatrank | +30 MP |
| Elexier | Heile Leben und Mana komplett |


## UI und HUD

Die Oberfläche trennt Erkundung und Kampf: In der Welt zeigt ein schlankes HUD nur Hinweis und Textbox, im Kampf übernimmt das Kampf-HUD mit Menüs und Zugleiste. Alle Widgets sind UMG; Logik liegt in C++-Basisklassen oder Blueprint-Funktionsbibliotheken.

| Bildschirm | Inhalt | Widget | Stand |
|---|---|---|---|
| Erkundungs-HUD | Interaktionshinweis „E – …“, Textbox mit Seitenanzeige „E ▸“; HP/MP geplant | `WBP_ExplorationHUD` | umgesetzt (HP/MP offen) |
| Kampf-HUD | Aktionsmenü, Zielauswahl, Zugleiste, HP/MP, Schadenszahlen, Element-Treffer | `WBP_BattleHUD`, `WBP_DamageNumber` | umgesetzt |
| Pausenmenü (Tab) | Status, Ausrüstung, Items, Techniken, System (Speichern/Beenden) | `WBP_PauseMenu` | umgesetzt |
| Textbox | Inschriften, Fundmeldungen, Rast, Gedanken des Helden | Teil des Erkundungs-HUD | umgesetzt |
| Abspann | „Fortsetzung folgt“ | – | geplant |

- **Eingabe:** Maus und Tastatur über Enhanced Input (`IMC_Default`); Gamepad ist ein Zusatz.
- **Lesbarkeit:** Hinweise und Textbox halbtransparent schwarz hinterlegt, unten mittig; die Welt bleibt frei.
- **Kampf und Pause:** Im Kampf sind Pausenmenü und Interaktion gesperrt; ein Kampfstart schließt eine offene Textbox.

## Inszenierung und Audio

Sequencer-Szenen rahmen die Geschichte, Niagara und MetaSounds geben Zaubern, Lagerfeuern und der Welt Gewicht. Selbst gebaute Effekte haben Vorrang, damit die Curriculum-Themen sichtbar werden.

| Bereich | Inhalt |
|---|---|
| Sequencer | Intro: Schiffbruch, Aufwachen am Strand, Schwenk zum Turm · wiederverwendbarer Kampfbeginn · Boss-Intro · Abspann „Fortsetzung folgt“ · Trailer per Movie Render Queue |
| Niagara | Feuer-, Eis- und Blitzzauber (selbst gebaut), Treffer-Funken, Level-Up, Lagerfeuer (`NS_Campfire` vorhanden), Truhen-Glow, Turm-Aura |
| Nebel | Volumen-Nebel (`BP_FogCube`) für das Gebirge und Atmosphäre; benötigt Volumetric Fog am ExponentialHeightFog |
| MetaSounds (Pflicht) | Schritte mit Zufallsvariation und Untergrund Sand/Gras/Stein · prozedurales Lagerfeuer-Knistern |
| MetaSounds (Bonus) | geschichtete Zauber-Sounds · Ambience Meer/Wind abhängig von der Höhe |
| Musik | lizenzfreie Tracks, Crossfade zwischen Erkundung und Kampf |

## Technische Architektur

Regeln mit viel Logik (Kampf, Speichern, Interaktion, KI-Entscheidungen, Zonenwechsel) stehen in C++ und sind mit Automation Tests abgesichert. Blueprints verbinden diese Systeme mit Meshes, Effekten und Widgets; alle Zahlenwerte liegen in Tabellen. Drei Ebenen: Inhalte in Blueprints, Regeln in C++, Werte in Tabellen.

- **Kampf-Logik** ist als reine Funktionen getrennt (`LTCombatMath`, `LTTurnQueue`, `LTLeveling`, `LTItems`) und dadurch ohne laufendes Spiel testbar.
- **Speichern und Weltzustand:** `LTWorldStateSubsystem` (GameInstance) hält besiegte Gegner und geöffnete Truhen über Levelwechsel; nach einer Niederlage stellt es den Helden nach dem Laden wieder her.
- **Zonenwechsel:** `LTZoneGate` (Trigger, Abblende, Arm-Sperre nach BeginPlay) ruft `TravelToZone` mit Ziel-Map und Ankunfts-Tag (`Portal=<Tag>` wählt den PlayerStart); Ziel-Maps werden vor dem Reisen geprüft.
- **Interaktion:** Jedes Objekt implementiert `ILTInteractable` (`Interact`, `GetInteractText`); Taste E wählt das nächste überlappende Objekt.
- **KI:** Behavior Tree mit eigenen Tasks und Services (nächster Wegpunkt, Aufgeben, Heimkehr), Entscheidungslogik in `LTEnemyAI`.
- **Welt-Werkzeuge:** Python unter `Tools/` mit reinem Rechenkern (testbar ohne Editor) und dünnem Editor-Teil: `Tools/Terrain` (Graybox-Export, Gelände, Layer-Gewichte, Prüfberichte für Wege, Boden und Sicherheitsabstände), `Tools/Dressing`.

## Performance

Ziel sind 60 FPS bei 1080p auf dem Entwicklungsrechner. Nanite für Megascans und schwere Meshes (z. B. Palmen mit ~200k Dreiecken), eine kalibrierte PCG-Dichte und eine Vorher/Nachher-Analyse mit Unreal Insights, `stat unit` und `stat gpu` sichern das ab; die Analyse ist Teil der Präsentation.

- **Budget je Außen-Map:** GPU-Zeit höchstens Graybox-Baseline / 0,8 (Baselines in `Tools/Terrain/graybox_<Map>.json`: Bucht 5,33 ms, Dschungel 5,94 ms, Gebirge 4,92 ms).
- **Stand Bucht (17.12.2026):** 6,6 ms nach Gelände und Dressing (Grenze 6,66 ms).

## Umsetzungsstand und Zeitplan

Der spielmechanische Kern steht seit dem 14.12.2026: Kampf komplett, Weltgegner mit KI, Inventar und Ausrüstung, Lagerfeuer mit Speichern, Truhen und Inschriften, Boss-Mechanik. Seit dem 16.12. gibt es vier durchspielbare Zonen-Maps mit Übergängen, generiertem Gelände und Landscape-Material; seit dem 17.12. ist die Bucht ausgestattet. Offen sind vor allem Dressing für Dschungel, Gebirge und Turmhalle, Gegner-Assets, MetaHuman, Inszenierung und Audio.

Abwesend: Wochenende 12./13.12., Weihnachten (24.–26.12.), Silvester/Neujahr. Akademie-Urlaub 21.12.–01.01. (Arbeit optional).

| Zeitraum | Ziel | Stand |
|---|---|---|
| 10.–11.12. | Git-Setup, Ordnerstruktur, Graybox-Level, Third-Person-Held | erledigt |
| 14.–18.12. | Meilenstein 1 – Kampf-Prototyp: Kontakt, Arena, Zugreihenfolge, Angriff/Verteidigen, Sieg, EP/Level-Up | erledigt am 10.12. |
| 21.–30.12. (optional) | Techniken und Elemente, Items, Flucht, Inventar/Ausrüstung, Pausenmenü, Behavior Tree in der Welt | erledigt am 10.–11.12. |
| 02.–09.01. | Welt: Landscape, PCG, Megascans, Licht, MetaHuman, Gegner-Assets · Lagerfeuer/Speichern · Truhen, Inschriften | Lagerfeuer, Truhen, Inschriften erledigt; Zonen-Graybox (M5a) und Gelände (M5b) am 16.12. erledigt; Dressing Bucht (M5c) am 17.12. erledigt |
| 10.–15.01. | Boss, Sequencer, Niagara, MetaSounds, Performance-Analyse | Boss-Mechanik (Graybox) am 14.12. erledigt |
| 16.–19.01. | Build, Trailer, Projektseite, Puffer | offen |

**Abgabe:** gepackter Windows-Build auf itch.io · Trailer (1–2 Min.) per Movie Render Queue · Projektseite mit Zuordnung Curriculum-Thema → Umsetzung, Multiplayer-Erklärung und Performance-Analyse (Grundlage der Präsentation). Namensnennungen (CC-BY) im Abspann und auf der Projektseite: Ancient Great Tower (AlexandruJ), Shipwrecked Boat (Arhidrona).

## Curriculum-Abdeckung

| Thema | Umsetzung in Lost Tower |
|---|---|
| Setup, Projektstruktur, Level Design | Ordnerstruktur, Git, vier Zonen-Maps (Bucht, Dschungel, Gebirge, Turmhalle) mit Übergängen |
| Asset-Import und Verwaltung | Fab- und Megascans-Import, Namenskonvention |
| Quixel Megascans | handplatzierte Schlüsselstellen, Felsen, Ruinen, Vegetation |
| PCG Volumes | Vegetation und Felsen auf Landscape und entlang Pfad-Spline |
| Materialien und Shading | Landscape-Material, Material Instances, Turm-Aura, Element-Effekte |
| Lighting außen/innen | feste Tageszeit außen, Fackelhalle mit Lumen |
| Game Mechanics (Blueprints) | Kampf, Inventar, Truhen, Lagerfeuer, Speichern |
| Character Animation und MetaHuman | MetaHuman-Held, Retargeting, Kampfanimationen |
| NPCs und Behaviour Trees | Patrouille, Verfolgung, Rückkehr; Kampf-KI |
| Sequencer | Intro, Kampfbeginn, Boss-Intro, Trailer |
| UI und HUD | Erkundungs-HUD, Kampf-HUD, Pausenmenü, Textbox |
| Niagara | Zauber, Treffer, Level-Up, Lagerfeuer |
| MetaSounds | Schritte, Lagerfeuer, Ambience |
| Performance und Profiling | Insights-Analyse mit Vorher/Nachher |
| Multiplayer | Konzept-Erklärung, optional Mini-Demo mit 2 Clients |

## Risiken und Ausweichpläne

| Risiko | Ausweichplan |
|---|---|
| Kein passendes animiertes Gegner- oder Golem-Asset auf Fab | anderer Boss, Gegner mit Graybox-Optik und einfachen Animationen |
| MetaHuman-Retargeting kostet zu viel Zeit | Held mit Mannequin aus dem Third-Person-Template |
| Performance mit PCG und Megascans unter 60 FPS | PCG-Dichte senken, Nanite und LODs prüfen, Insights-Analyse als Präsentationsthema |
| Weltbau dauert länger als geplant | Kürzungsreihenfolge (Berg-Schleifen → Dschungel-Schleifen → Gegnergruppen); Turmhalle hat Vorrang vor Weite |
| Editor-Abstürze bei Live Coding neuer Klassen oder Reflexionsänderungen | neue Klassen und UPROPERTY-Änderungen nur per vollständigem Build |

## Später, falls Zeit bleibt

Gamepad-Steuerung · Erstschlag von hinten · Skill-Baum · Status-Effekte (Gift, Schlaf) · Händler-NPC und Gold · Turmspitze als weiteres Level · Multiplayer-Mini-Demo
