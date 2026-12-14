# M4a – Golem-Bosskampf & gewichtete Gegner-Aktionswahl (Design)

Datum: 14.12.2026 · Status: vom Nutzer freigegeben

## Absicht
GDD: „Golem-Boss: 2 Phasen. Unter 50 % HP: Wut, neue Element-Schwäche, aufgeladener Angriff mit einer
Runde Vorwarnung (Verteidigen lohnt sich).“ · „Gegner-KI: gewichtet zufällige Aktionswahl (z. B. 70 % Angriff,
30 % Spezial)“ · „Flucht beim Boss gesperrt“. Der Boss ist der Höhepunkt der Power-Fantasy und soll die
Kampfsysteme (Elemente, Verteidigen, Techniken) gemeinsam fordern.

## Ziele
- Gegner wählen pro Zug gewichtet zufällig zwischen normalem Angriff und Spezialaktion „Aufladen“.
- Aufladen: Zug 1 kündigt an („<Name> sammelt Kraft …“), der nächste eigene Zug des Gegners ist ein
  aufgeladener Schlag (Schaden × Faktor, Standard 2,0). Verteidigen halbiert ihn wie jeden Angriff.
- Wut (Phase 2): beim ersten Fall auf ≤ Schwelle (Standard 50 %) der Max-HP einmalig Meldung
  „<Name> gerät in Wut!“, Stärke-Bonus, neue Spezialchance, neue Schwäche/Resistenz.
- Flucht gesperrt über vorhandenes `bBlocksFlee`.
- Golem als Zeile in DT_Enemies, Graybox-Platzierung in L_Graybox.

## Nicht-Ziele
- Kein Boss-Intro (Sequencer), keine Niagara-Effekte, kein eigenes Golem-Mesh – spätere Meilensteine.
- Keine Platzierung auf der Insel/Turmhalle (Nutzerarbeit; L_Island nicht anfassen).
- Keine Status-Effekte, keine weiteren Spezialaktionen.

## Anti-Ziele
- Krabbe/Goblin dürfen sich nicht verändern (Spezialchance 0 → Verhalten identisch, bestehende Tests grün).
- Kein Aufladen, das den Helden ohne Vorwarnung trifft; Warnung muss im Kampf-HUD sichtbar sein.

## Ansätze
1. **Datengetrieben in FLTEnemyRow + reine Logik in LTCombatMath (gewählt).** Neue Spalten, Entscheidungen als
   testbare freie Funktionen, BattleManager führt aus. Keine neue UCLASS, alle Gegner profitieren.
2. Eigene Boss-Klasse/Komponente mit Phasen-Logik: flexibler, aber neue UCLASS, Sonderpfad im Manager, schlechter testbar.
3. Behavior-Tree im Kampf: überdimensioniert für zwei Aktionen.

## Entscheidungen
- `FLTEnemyRow` neu: `SpecialChance` (0–1), `ChargeMultiplier` (2,0), `EnrageThreshold` (0 = keine Wut),
  `EnrageStrengthBonus` (Anteil, z. B. 0,3), `EnrageSpecialChance`, `EnrageWeakness`, `EnrageResistance`.
- Kampfzustand pro Gegner in `ULTCombatantComponent` (`bCharging`, `bEnraged` + kopierte Wut-Daten).
- Golem (Claude-Entscheidung, auf Level ~8–10 ausgelegt, im Plan feinjustiert): Phase 1 Schwäche Eis,
  Resistenz Feuer; Phase 2 Schwäche Feuer („glühender Kern“), Resistenz Eis; Flucht gesperrt.
- Wut wird nach Schadensanwendung geprüft (auch durch Heldentreffer); greift nur einmal; tote Gegner werden nicht wütend.
- Läuft gerade eine Aufladung, wenn Wut eintritt, bleibt sie bestehen.
- Neue Spalten → Rider-Build nötig (gebündelt in einem Schritt).

## Dem Umsetzer überlassen
Genaue Golem-Werte, Meldungstexte im Detail, Testaufteilung, Darstellung über das bestehende `OnActionUsed`.
