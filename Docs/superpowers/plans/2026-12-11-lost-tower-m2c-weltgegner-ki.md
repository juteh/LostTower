# Lost Tower M2c – Gegner in der Welt (Behavior Tree) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Overworld-Gegner patrouillieren, sehen den Helden, verfolgen ihn, geben auf und kehren heim; besiegte Gegner bleiben weg bis `ResetDefeatedEnemies`.

**Architecture:** Pure Logik in `LTEnemyAI` (Namespace) und `FLTDefeatedRegistry`, getestet per Automation. `ULTOverworldEnemyComponent` (Daten + Zustände Besiegt/Heimkehr/Kampfpause) auf BP_OverworldEnemy, `ALTOverworldAIController` (Sicht-Perception → Blackboard, startet BT), zwei BT-Bausteine in C++, BT/Blackboard als Assets. `ALTBattleManager::ReturnToWorld` ruft die Komponente statt `Destroy`.

**Tech Stack:** UE 5.9 C++ (Modul `Prototype`), AIModule, NavigationSystem, GameplayTasks, Behavior Tree, AI Perception, Automation Tests.

**Spec:** `Docs/superpowers/specs/2026-12-11-lost-tower-m2c-weltgegner-ki-design.md`

## Global Constraints

- Alle neuen UCLASS/UPROPERTY/Module in Task 1 (ein Voll-Build durch den Nutzer); danach nur Rümpfe per Live Coding.
- Tests im Namespace `LTTestM2c`, Testnamen `LostTower.EnemyAI.*`, `LostTower.WorldState.*`.
- Startwerte: SightRadius 1200, LoseSightRadius 1500, LeashDistance 2000, LoseDistance 1600, PatrolWaitSeconds 2, Sichtwinkel 70°.
- Blackboard-Keys exakt: `TargetActor` (Object/Actor), `HomeLocation` (Vector), `PatrolLocation` (Vector), `bReturning` (Bool).
- Nur L_Graybox und `Content/LostTower/AI` anfassen, nicht L_Island.

## Review Focus

1. Gegner ohne Wegpunkte → steht an Home und wartet (NextPatrolIndex mit Num 0 → INDEX_NONE, Task setzt PatrolLocation = Home).
2. Held flieht → der bekämpfte Gegner kehrt heim und ignoriert Sichtungen bis Home erreicht (Test: ShouldIgnoreSighting).
3. Kampf läuft → kein Weltgegner bewegt sich (PIE-Check in Task 4).
4. Zwei Gegner, einer besiegt → nur dieser versteckt; Reset holt ihn an Home zurück (Registry-Test + PIE).
5. Gegner ohne Komponente (alter Stand) → ReturnToWorld zerstört ihn wie bisher.

---

### Task 1: C++-Grundgerüst (Module, Klassen, Pure-Logik + Tests)

**Files:**
- Modify: `Source/Prototype/Prototype.Build.cs` (Public: `AIModule`, `NavigationSystem`, `GameplayTasks`)
- Create: `Source/Prototype/AI/LTEnemyAI.h/.cpp`, `AI/LTDefeatedRegistry.h/.cpp` (+ `ULTWorldStateSubsystem`), `AI/LTOverworldEnemyComponent.h/.cpp`, `AI/LTOverworldAIController.h/.cpp`, `AI/BTTask_LTNextPatrolPoint.h/.cpp`, `AI/BTService_LTCheckGiveUp.h/.cpp`, `AI/BTTask_LTFinishReturn.h/.cpp`
- Test: `Source/Prototype/Tests/LTEnemyAITests.cpp`

**Interfaces (Produces):**
- `int32 LTEnemyAI::NextPatrolIndex(int32 Current, int32 Num)` – Num<=0 → INDEX_NONE; sonst (Current+1) mod Num, Current<0 → 0.
- `bool LTEnemyAI::ShouldGiveUp(const FVector& Home, const FVector& Self, const FVector& Target, float LeashDistance, float LoseDistance)` – Dist2D(Self,Home)>Leash || Dist2D(Self,Target)>Lose.
- `bool LTEnemyAI::ShouldIgnoreSighting(bool bReturning, bool bDefeated, bool bBattlePaused, bool bImmune)` – OR aller.
- `struct FLTDefeatedRegistry { TSet<FName> Ids; void Mark(FName); bool Contains(FName) const; int32 Reset(); }` (Reset gibt Anzahl zurück).
- `ULTWorldStateSubsystem : UGameInstanceSubsystem` – BlueprintCallable `MarkDefeated(FName)`, `IsDefeated(FName)`, `ResetDefeatedEnemies()`; `FLTOnEnemiesReset OnEnemiesReset`.
- `ULTOverworldEnemyComponent : UActorComponent` – UPROPERTY EditAnywhere `TArray<TObjectPtr<AActor>> PatrolPoints`, `PatrolWaitSeconds`, `SightRadius`, `LoseSightRadius`, `LeashDistance`, `LoseDistance`; VisibleAnywhere `FVector HomeLocation`, `int32 PatrolIndex = INDEX_NONE`, `bool bDefeated`, `bool bReturning`, `bool bBattlePaused`. Funktionen `GetEnemyId()` (Owner-FName), `SetDefeated()`, `Revive()`, `ReturnHome()`, `AdvancePatrol(FVector& OutLocation)`.
- `ALTOverworldAIController : AAIController` – UPROPERTY `TObjectPtr<UBehaviorTree> BehaviorTree`, Perception-Komponente mit Sichtkonfig.
- `UBTTask_LTNextPatrolPoint`, `UBTTask_LTFinishReturn` (bReturning in BB + Komponente auf false), `UBTService_LTCheckGiveUp`.

- [ ] Step 1: Tests schreiben: `LostTower.EnemyAI.NextPatrolIndex` (0,3→1; 2,3→0; -1,3→0; 0,0→INDEX_NONE; 5,1→0), `LostTower.EnemyAI.ShouldGiveUp` (Leine überschritten → true; Ziel zu weit → true; beides innerhalb → false; nur Z-Abstand groß → false), `LostTower.EnemyAI.ShouldIgnoreSighting` (alle false → false; je eines true → true), `LostTower.WorldState.Registry` (Mark A,B; Contains A true, C false; Mark A doppelt → Num 2; Reset → 2, danach Contains A false).
- [ ] Step 2: Alle Header/Klassen anlegen (Rümpfe dürfen leer sein), Build.cs ändern.
- [ ] Step 3: Pure-Logik implementieren.
- [ ] Step 4: Nutzer: Voll-Build (Editor zu, Rider `PrototypeEditor Win64 Development`, Editor auf). Erwartet: Build grün.
- [ ] Step 5: Tests laufen lassen. Erwartet: neue 4 grün, Suite 52/52.

### Task 2: Komponente, Controller, BT-Bausteine (Rümpfe)

**Consumes:** Task 1. Rümpfe per Live Coding.
- Komponente BeginPlay: HomeLocation = Owner-Location; Subsystem prüfen → besiegt ⇒ `SetDefeated()`; an `OnEnemiesReset` binden → `Revive()` falls bDefeated; BattleManager suchen, an `OnBattleStarted` (bBattlePaused=true, BrainComponent->PauseLogic, StopMovement) und `OnBattleEnded` (bBattlePaused=false, ResumeLogic) binden.
- `SetDefeated`: bDefeated, Subsystem->MarkDefeated, Actor verstecken, Kollision aus, BrainComponent->StopLogic, Bewegung stoppen.
- `Revive`: bDefeated=false, Teleport auf Home, sichtbar, Kollision an, RestartLogic, Blackboard zurücksetzen.
- `ReturnHome`: bReturning=true, Blackboard `TargetActor` leeren, `bReturning`=true.
- Controller: OnPossess → RunBehaviorTree, Blackboard `HomeLocation` setzen, Sichtradien aus Komponente. Perception-Update: Spieler-Pawn gesehen und nicht `ShouldIgnoreSighting` → `TargetActor` setzen; verloren → nichts (Service entscheidet).
- Task NextPatrolPoint: `AdvancePatrol` → `PatrolLocation` setzen (ohne Punkte Home), Succeeded.
- Service CheckGiveUp (Intervall 0.3): TargetActor gesetzt und `ShouldGiveUp` → Target leeren, `bReturning` setzen (BB + Komponente).
- `ALTBattleManager::ReturnToWorld`: Sieg + Komponente → `SetDefeated()`, Sieg ohne → Destroy; sonst Komponente → `ReturnHome()`.
- [ ] Live Coding kompilieren, Erwartet: Success; Suite grün.

### Task 3: Assets (Blackboard, BT, BP_OverworldEnemy, NavMesh)

- `Content/LostTower/AI/BB_OverworldEnemy` mit den vier Keys; `BT_OverworldEnemy`: Root → Selector:
  1. Sequence [Decorator Blackboard `bReturning` Is Set] → MoveTo `HomeLocation` (AcceptableRadius 50) → `BTTask_LTFinishReturn`
  2. Sequence [Decorator `TargetActor` Is Set, Observer Aborts Both, Service CheckGiveUp] → MoveTo `TargetActor`
  3. Sequence → NextPatrolPoint → MoveTo `PatrolLocation` → Wait `PatrolWaitSeconds` (2 s)
- BP_OverworldEnemy: Komponente `OverworldEnemy`, AIControllerClass = `ALTOverworldAIController` (BT gesetzt), AutoPossessAI = PlacedInWorldOrSpawned.
- L_Graybox: NavMeshBoundsVolume über die Graybox-Fläche, 2 TargetPoints je Gegner.
- [ ] Erwartet: NavMesh gebaut (NavMeshToolset), Assets gespeichert.

### Task 4: PIE-Verifikation + Commit

- [ ] Gegner patrouilliert (Position ändert sich über 4 s).
- [ ] Held in Sicht → Gegner nähert sich; Held weit weg → Gegner kehrt heim.
- [ ] Kampf: Gegner 1 steht während des Kampfes still; Sieg → versteckt, `IsDefeated` true; `ResetDefeatedEnemies` → wieder sichtbar an Home.
- [ ] Flucht → Gegner `bReturning`, läuft heim.
- [ ] Suite grün, GDD-Zeile aktualisieren, Commit `feat: overworld enemy AI with behavior tree`.
