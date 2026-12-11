# M2c – Gegner in der Welt (Behavior Tree) – Design

Freigegeben vom Nutzer am 11.12.2026 („mach einfach weiter“). Quelle: GDD „Gegner in der Welt (Behavior Tree)“.

## Ziel

Sichtbar platzierte Overworld-Gegner patrouillieren zwischen Wegpunkten, nehmen den Helden per AI Perception (Sicht) wahr,
verfolgen ihn, geben bei großem Abstand auf und kehren zum Startpunkt zurück. Berührung startet den Kampf (besteht bereits),
danach kurze Unverwundbarkeit (besteht: `PostBattleImmunitySeconds`). Besiegte Gegner bleiben weg, bis am Lagerfeuer gerastet wird.

**Nicht-Ziele:** Lagerfeuer selbst (Block 02.–09.01.), Animationen/echte Gegner-Assets, Erstschlag von hinten, EQS.
**Anti-Ziele:** Weltgegner bewegen sich während eines Kampfes; der Held wird nach Flucht sofort wieder angegriffen.

## Ansätze

1. **C++-Logik + BT-Asset (gewählt):** Pure-Funktionen (Wegpunkt-Index, Aufgeben-Regel, Besiegt-Liste) testbar in C++;
   AI-Controller mit Perception, zwei BT-Bausteine in C++; Behavior Tree/Blackboard als Assets über die BehaviorTreeToolset.
   Passt zur bisherigen Projektaufteilung (Logik C++ + Tests, Verdrahtung in Assets) und erfüllt die Rubrik „NPCs & Behaviour Trees“.
2. Alles in Blueprint-BT-Tasks: nicht automatisiert testbar, DSL-Aufwand höher. Verworfen.
3. StateTree statt BT: GDD und Rubrik verlangen ausdrücklich Behavior Tree. Verworfen.

## Entscheidungen (Claude, delegiert)

- Module `AIModule`, `NavigationSystem`, `GameplayTasks` in Prototype.Build.cs (Full Build nötig).
- `LTEnemyAI` (Namespace, pure): `NextPatrolIndex(Current, Num)` mit Umlauf; `ShouldGiveUp(Home, Self, Target, LeashDistance, LoseDistance)`.
- `FLTDefeatedRegistry` (pure Struct) + `ULTWorldStateSubsystem` (GameInstanceSubsystem): `MarkDefeated(Id)`, `IsDefeated(Id)`,
  `ResetDefeatedEnemies()` mit Delegate `OnEnemiesReset`. Id = Actor-Name im Level (stabil für platzierte Actors).
- `ULTOverworldEnemyComponent` auf BP_OverworldEnemy: `PatrolPoints` (TargetPoints), `PatrolWaitSeconds`, `SightRadius`,
  `LeashDistance`, `LoseDistance`, `HomeLocation`. Funktionen `SetDefeated` (verstecken, Kollision aus, KI stoppen),
  `Revive` (zurück an Home, sichtbar, KI an), `ReturnHome`. Pausiert BT bei `OnBattleStarted`, setzt bei `OnBattleEnded` fort.
- `ALTOverworldAIController`: Sicht-Perception (nur Spieler-Pawn), schreibt Blackboard-Keys `TargetActor`, `HomeLocation`,
  `PatrolLocation`, `bReturning`; ignoriert Sichtungen, solange `bReturning` oder Encounter-Immunität aktiv.
- BT-Bausteine C++: `UBTTask_LTNextPatrolPoint` (setzt `PatrolLocation`), `UBTService_LTCheckGiveUp` (löscht Target, setzt `bReturning`).
- BT `BT_OverworldEnemy`: Selector [Returning → MoveTo Home → Flag löschen] [Target gesetzt → MoveTo Target (Service)] [Patrouille: NextPatrolPoint → MoveTo → Wait].
- `ALTBattleManager::ReturnToWorld`: Sieg → hat Gegner die Komponente, `SetDefeated` statt Destroy; Flucht/Niederlage → `ReturnHome`.
- NavMeshBoundsVolume in L_Graybox (nicht L_Island).

## Dem Bauer überlassen

Konkrete Zahlenwerte (Sicht 1200, Leine 2000, Verlust 1600, Wartezeit 2 s als Startwerte), Patrouillenpunkte in L_Graybox.
