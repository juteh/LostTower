# Lost Tower – Setup + Meilenstein 1 (Kampf-Prototyp) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** In einer Graybox läuft der Held herum, berührt einen Gegner, kämpft rundenbasiert (Angriff/Verteidigen, geschwindigkeitsbasierte Zugreihenfolge) in einer Arena, gewinnt EP und steigt im Level auf – oder verliert und startet neu.

**Architecture:** Reine Kampfregeln (Schaden, Zugreihenfolge, Leveling, Kampfausgang) liegen als plain C++ in `Source/Prototype/Combat/` und werden mit Unreal Automation Tests getestet. Zustand und Ablauf tragen drei UCLASSes (`ULTCombatantComponent`, `ALTBattleArena`, `ALTBattleManager`), die Blueprints (Held, Gegner, HUD) per Delegates und BlueprintCallable-Funktionen nutzen. Inhalte/Daten liegen in Data Table + Curve Table unter `/Game/LostTower/`.

**Tech Stack:** Unreal Engine 5.9 (Launcher-Build `C:\Program Files\Epic Games\UE_5.9`), C++-Modul `Prototype`, Blueprints/UMG, Enhanced Input, Automation Test Framework, Git + Git LFS (GitHub).

**Spec:** `Docs/GDD.md`

## Global Constraints

- Klassenpräfix C++: `LT` (`FLT…`, `ULT…`, `ALT…`, Namespaces `LTCombatMath`, `LTLeveling`). C++-Modul bleibt `Prototype`.
- Eigene Assets nur unter `/Game/LostTower/{Core, Characters, Combat, Items, UI, Maps, VFX, Audio}`. Fab-/Template-Importe bleiben in ihren eigenen Ordnern.
- Asset-Präfixe: `BP_`, `WBP_`, `DT_`, `CT_`, `M_`, `MI_`, `L_`.
- Test-Namen beginnen mit `LostTower.` und laufen per Editor-Konsole `Automation RunTests LostTower`. Erwartet im Output Log: `Result={Success}` für jeden Test, kein `Result={Fail}`.
- Kampfaktionen in M1: **Angriff** und **Verteidigen**. Buttons „Technik“ und „Item“ sichtbar, aber deaktiviert. Flucht kommt nicht in M1.
- Maximallevel **10**.
- **Git:** Claude führt keine schreibenden Git-Befehle aus. Jeder „Commit“-Schritt heißt: Claude nennt die Befehle, der Nutzer führt sie aus.
- **C++-Builds:** Neue Dateien/UCLASS/USTRUCT/UPROPERTY → Editor schließen, in IDE bauen (`PrototypeEditor Win64 Development`), Editor neu öffnen. Reine Funktionsrumpf-Änderungen → Live Coding (Ctrl+Alt+F11 bzw. Live-Coding-Toolset).
- UI-Texte auf Deutsch.

## Review Focus

1. **Gleichstand in der Zugreihenfolge** (gleiche Geschwindigkeit/gleicher Zeitpunkt) → deterministisch: höhere Geschwindigkeit zuerst, dann kleinere Id (Held = Id 0). Test in Task 4.
2. **Gegner stirbt, während er noch in der Zugvorschau steht** → er verschwindet sofort aus Queue und Vorschau, kommt nie mehr dran. Test in Task 4 (`Remove`) + PIE-Check in Task 9.
3. **Zweiter Gegnerkontakt während eines Kampfes oder direkt danach** → wird ignoriert (`StartBattle` gibt `false`, 3 s Immunität nach Kampfende). PIE-Check in Task 8.
4. **EP über mehrere Level auf einmal und am Maximallevel** → mehrere Level-Ups in einem Aufruf; bei Level 10 keine weitere Steigerung, EP gedeckelt. Test in Task 5.
5. **Held stirbt** → keine EP, keine weiteren Gegnerzüge, Niederlage-Panel, Level-Neustart. Test `EvaluateOutcome` in Task 3 + PIE-Check in Task 9.

---

### Task 1: Repository-Hygiene und Projektstruktur

**Files:**
- Create: `.gitignore`, `.gitattributes`
- Create (Content Browser): Ordner `/Game/LostTower/{Core, Characters, Combat, Items, UI, Maps, VFX, Audio}`

**Interfaces:**
- Produces: Ordnerstruktur, die alle folgenden Tasks nutzen.

- [ ] **Step 1: `.gitignore` schreiben** – ignoriert `Binaries/`, `DerivedDataCache/`, `Intermediate/`, `Saved/`, `.vs/`, `.idea/`, `*.sln`, `*.slnx`, `*.suo`, `*.VC.db`, `*.opensdf`, `*.sdf`; behält `Docs/`.
- [ ] **Step 2: `.gitattributes` schreiben** – LFS für `*.uasset *.umap *.png *.jpg *.tga *.psd *.exr *.hdr *.fbx *.obj *.wav *.mp3 *.ogg *.mp4 *.ttf *.otf`; `* text=auto`.
- [ ] **Step 3: Content-Ordner anlegen** (per MCP oder Content Browser).
- [ ] **Step 4: Nutzer initialisiert das Repo**

```bash
git init -b main
git lfs install
git add .
git status   # erwartet: keine Dateien aus Binaries/, Intermediate/, Saved/, DerivedDataCache/
git commit -m "chore: initial Lost Tower project setup"
git remote add origin https://github.com/<user>/lost-tower.git
git push -u origin main
```

Expected: `git lfs ls-files` listet nach dem ersten Asset-Commit die `.uasset`-Dateien.

---

### Task 2: C++-Grundgerüst und Testlauf

**Files:**
- Modify: `Source/Prototype/Prototype.Build.cs` – `"UMG"` zu `PublicDependencyModuleNames`
- Create: `Source/Prototype/Combat/LTCombatTypes.h`
- Create: `Source/Prototype/Combat/LTCombatMath.h/.cpp`
- Create: `Source/Prototype/Combat/LTTurnQueue.h/.cpp`
- Create: `Source/Prototype/Combat/LTLeveling.h/.cpp`
- Create: `Source/Prototype/Combat/LTCombatantComponent.h/.cpp`
- Create: `Source/Prototype/Combat/LTBattleArena.h/.cpp`
- Create: `Source/Prototype/Combat/LTBattleManager.h/.cpp`
- Create: `Source/Prototype/Tests/LTCombatTests.cpp`

Alle Deklarationen aus den Interfaces-Blöcken der Tasks 3–7 werden **hier** angelegt, mit Stub-Rümpfen (`return 0;`, `return {};`, leere Funktionen). Grund: nur ein Voll-Build mit Editor-Neustart; Tasks 3–7 ändern danach nur Rümpfe und Tests (Live Coding).

`LTCombatTypes.h` enthält:

```cpp
UENUM(BlueprintType) enum class ELTTeam : uint8 { Hero, Enemy };
UENUM(BlueprintType) enum class ELTBattleOutcome : uint8 { Ongoing, Victory, Defeat };
UENUM(BlueprintType) enum class ELTBattleState : uint8 { Idle, PlayerTurn, EnemyTurn, Victory, Defeat };

USTRUCT(BlueprintType) struct FLTCombatStats {
  // alle UPROPERTY(EditAnywhere, BlueprintReadWrite), int32
  Level=1, Experience=0, MaxHP=1, HP=1, MaxMP=0, MP=0, Strength=1, Magic=1, Defense=0, Speed=1
};

USTRUCT(BlueprintType) struct FLTEnemyRow : public FTableRowBase {
  FText DisplayName; FLTCombatStats Stats; int32 ExperienceReward=0; FLinearColor GrayboxColor=FLinearColor::Red;
};
```

- [ ] **Step 1: Dateien mit Deklarationen + Stubs anlegen, Build.cs ergänzen.**
- [ ] **Step 2: Smoke-Test in `LTCombatTests.cpp`:** `LostTower.Smoke` – `TestTrue("runs", true)`.
- [ ] **Step 3: Nutzer schließt Editor, baut `PrototypeEditor Win64 Development`, öffnet Editor.** Expected: Build ohne Fehler.
- [ ] **Step 4: `Automation RunTests LostTower` ausführen.** Expected: `LostTower.Smoke` → `Result={Success}`.
- [ ] **Step 5: Commit (Nutzer)** – `feat: C++ combat skeleton and test harness`

---

### Task 3: Kampfmathematik und Kampfausgang

**Files:**
- Modify: `Source/Prototype/Combat/LTCombatMath.cpp`
- Test: `Source/Prototype/Tests/LTCombatTests.cpp`

**Interfaces:**
- Produces:
  - `int32 LTCombatMath::PhysicalDamage(int32 Strength, int32 Defense, bool bTargetDefending, float Variance)`
  - `float LTCombatMath::RollVariance(FRandomStream& Stream)` → gleichverteilt in [0.9, 1.1]
  - `ELTBattleOutcome LTCombatMath::EvaluateOutcome(const TArray<FLTCombatStats>& Heroes, const TArray<FLTCombatStats>& Enemies)`

Formel: `Base = Strength*2 - Defense`; `Dmg = RoundToInt(Base * Variance)`; verteidigt → `RoundToInt(Dmg * 0.5f)`; Ergebnis mindestens 1.
Ausgang: alle Helden HP ≤ 0 → `Defeat` (hat Vorrang); sonst alle Gegner HP ≤ 0 → `Victory`; sonst `Ongoing`.

- [ ] **Step 1: Failing Tests**

```cpp
// LostTower.Combat.PhysicalDamage
TestEqual("basic",      PhysicalDamage(8, 3, false, 1.0f), 13);
TestEqual("defending",  PhysicalDamage(8, 3, true,  1.0f), 7);
TestEqual("minimum 1",  PhysicalDamage(2, 10, false, 1.0f), 1);
TestEqual("variance+",  PhysicalDamage(10, 0, false, 1.1f), 22);
TestEqual("variance-",  PhysicalDamage(10, 0, false, 0.9f), 18);
// LostTower.Combat.RollVariance – 1000 Würfe mit FRandomStream(42), alle in [0.9, 1.1]
// LostTower.Combat.EvaluateOutcome
//   Held HP 5, Gegner {0, 3}  → Ongoing
//   Held HP 5, Gegner {0, 0}  → Victory
//   Held HP 0, Gegner {0, 3}  → Defeat
//   Held HP 0, Gegner {0, 0}  → Defeat
```

- [ ] **Step 2: Tests laufen lassen** – Expected: FAIL (Stubs geben 0 / Ongoing zurück).
- [ ] **Step 3: Rümpfe implementieren, Live Coding.**
- [ ] **Step 4: Tests laufen lassen** – Expected: alle `LostTower.Combat.*` `Result={Success}`.
- [ ] **Step 5: Commit (Nutzer)** – `feat: damage formula and battle outcome rules`

---

### Task 4: Geschwindigkeitsbasierte Zugreihenfolge

**Files:**
- Modify: `Source/Prototype/Combat/LTTurnQueue.cpp`
- Test: `Source/Prototype/Tests/LTCombatTests.cpp`

**Interfaces:**
- Produces (plain C++ class `FLTTurnQueue`):
  - `void Add(int32 Id, int32 Speed)` – erster Zeitpunkt = `Delay(Speed)`
  - `void Remove(int32 Id)`
  - `int32 PopNext()` – liefert Id mit kleinstem Zeitpunkt, plant sie bei `Zeitpunkt + Delay(Speed)` neu ein; `INDEX_NONE` wenn leer
  - `TArray<int32> Preview(int32 Count) const` – simuliert `PopNext` ohne Zustand zu ändern
  - `static int32 Delay(int32 Speed)` = `FMath::DivideAndRoundUp(1000, FMath::Max(Speed, 1))`
- Gleichstand: höhere Speed zuerst, dann kleinere Id.

- [ ] **Step 1: Failing Tests**

```cpp
// LostTower.Combat.TurnQueue.FasterActsMoreOften
Q.Add(0, 10); Q.Add(1, 20);
TestEqual("preview", Q.Preview(6), TArray<int32>{1, 1, 0, 1, 1, 0});
// danach 6× PopNext → dieselbe Folge; Preview hat Queue nicht verändert
// LostTower.Combat.TurnQueue.TieBreaksBySmallerId
Q.Add(1, 10); Q.Add(0, 10);  → Preview(4) == {0, 1, 0, 1}
// LostTower.Combat.TurnQueue.RemoveDropsFromPreview
Q.Add(0,10); Q.Add(1,20); Q.Add(2,15); Q.Remove(1); → Preview(4) enthält keine 1
// LostTower.Combat.TurnQueue.EmptyReturnsNone
PopNext() == INDEX_NONE; Preview(3).Num() == 0
```

- [ ] **Step 2: Tests laufen lassen** – Expected: FAIL.
- [ ] **Step 3: Implementieren** (TArray von `{Id, Speed, NextTime}`; lineare Suche nach Minimum reicht für ≤ 4 Teilnehmer). Live Coding.
- [ ] **Step 4: Tests laufen lassen** – Expected: PASS.
- [ ] **Step 5: Commit (Nutzer)** – `feat: speed-based turn queue`

---

### Task 5: Leveling mit Curve Table

**Files:**
- Modify: `Source/Prototype/Combat/LTLeveling.cpp`
- Create: `Content/LostTower/Combat/CT_HeroGrowth.csv` (Quelldatei) → Import als `/Game/LostTower/Combat/CT_HeroGrowth` (Curve Table, Interpolation Constant)
- Test: `Source/Prototype/Tests/LTCombatTests.cpp`

**Interfaces:**
- Produces:
  - `constexpr int32 LTLeveling::MaxLevel = 10;`
  - `void LTLeveling::ApplyLevelStats(FLTCombatStats& Stats, int32 Level, const UCurveTable& Growth)` – setzt Level und alle Max-Werte/Attribute auf die Kurvenwerte; HP/MP auf Max
  - `int32 LTLeveling::AddExperience(FLTCombatStats& Stats, int32 Amount, const UCurveTable& Growth)` – gibt Anzahl Level-Ups zurück; pro Level-Up steigen HP/MP um die Differenz der Max-Werte (kein Vollheilen); ab Level 10 wird `Experience` auf `XPTotal(10)` gedeckelt
- Curve-Zeilen: `XPTotal, MaxHP, MaxMP, Strength, Magic, Defense, Speed`

`CT_HeroGrowth.csv`:

```
Name,1,2,3,4,5,6,7,8,9,10
XPTotal,0,20,50,100,170,260,380,530,720,950
MaxHP,40,52,65,79,94,110,127,145,164,184
MaxMP,10,13,16,20,24,28,33,38,43,50
Strength,8,10,12,14,16,18,21,24,27,30
Magic,6,8,10,12,14,17,20,23,26,30
Defense,4,5,6,8,9,11,12,14,16,18
Speed,10,11,11,12,13,13,14,15,15,16
```

- [ ] **Step 1: Failing Tests** (Curve Table im Test per `UCurveTable::CreateTableFromCSVString` aus obigem CSV)

```cpp
// LostTower.Leveling.ApplyLevel1 → Level 1, MaxHP 40, HP 40, Strength 8, Speed 10
// LostTower.Leveling.SingleLevelUp  → L1, AddExperience(20) == 1; Level 2, MaxHP 52
// LostTower.Leveling.KeepsDamage    → L1 HP 30/40, AddExperience(20) → HP 42/52
// LostTower.Leveling.MultiLevelUp   → L1, AddExperience(100) == 3; Level 4
// LostTower.Leveling.CapAtMax       → L9 Exp 720, AddExperience(5000) == 1; Level 10, Experience 950;
//                                      erneut AddExperience(100) == 0, Experience 950
// LostTower.Leveling.BelowThreshold → L1, AddExperience(19) == 0; Experience 19
```

- [ ] **Step 2: Tests laufen lassen** – Expected: FAIL.
- [ ] **Step 3: Implementieren, Live Coding.**
- [ ] **Step 4: Tests laufen lassen** – Expected: PASS.
- [ ] **Step 5: CSV im Editor als Curve Table importieren** → `CT_HeroGrowth`; im Editor prüfen: Zeile `MaxHP` bei Key 10 = 184.
- [ ] **Step 6: Commit (Nutzer)** – `feat: hero leveling from curve table`

---

### Task 6: Combatant-Komponente und Gegnerdaten

**Files:**
- Modify: `Source/Prototype/Combat/LTCombatantComponent.cpp`
- Create (Editor): `/Game/LostTower/Combat/DT_Enemies` (Data Table, Row Struct `FLTEnemyRow`)
- Test: `Source/Prototype/Tests/LTCombatTests.cpp`

**Interfaces:**
- Produces (`ULTCombatantComponent : UActorComponent`, `BlueprintSpawnableComponent`):
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) FLTCombatStats Stats;`
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) ELTTeam Team = ELTTeam::Enemy;`
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) FText DisplayName;`
  - `UPROPERTY(BlueprintReadOnly) bool bDefending = false;`
  - `UPROPERTY(BlueprintReadOnly) int32 ExperienceReward = 0;`
  - `UFUNCTION(BlueprintCallable) int32 ReceiveDamage(int32 Amount);` – zieht HP ab (nicht unter 0), gibt tatsächlichen Schaden zurück, broadcastet `OnHealthChanged`, bei Übergang auf 0 einmalig `OnDied`
  - `UFUNCTION(BlueprintPure) bool IsAlive() const;`
  - `void InitFromEnemyRow(const FLTEnemyRow& Row);` – übernimmt Stats, DisplayName, ExperienceReward; HP=MaxHP
  - `UFUNCTION(BlueprintCallable) void ApplyHeroLevel(int32 Level, UCurveTable* Growth);` – ruft `LTLeveling::ApplyLevelStats` (genutzt von `BP_Hero` in Task 8)
  - Delegates: `FLTOnHealthChanged OnHealthChanged(int32 HP, int32 MaxHP)`, `FLTOnDied OnDied()` (BlueprintAssignable)

`DT_Enemies`-Zeilen:

| Row | DisplayName | MaxHP | Strength | Defense | Speed | ExperienceReward | GrayboxColor |
|---|---|---|---|---|---|---|---|
| `Crab` | Riesenkrabbe | 18 | 7 | 3 | 6 | 8 | orange |
| `Goblin` | Dschungel-Goblin | 14 | 6 | 2 | 12 | 7 | grün |

(Level 1, MP 0, Magic 1.)

- [ ] **Step 1: Failing Tests** (Komponente per `NewObject<ULTCombatantComponent>()`)

```cpp
// LostTower.Combatant.ReceiveDamage → HP 10, ReceiveDamage(4) == 4, HP 6
// LostTower.Combatant.Overkill      → HP 3,  ReceiveDamage(10) == 3, HP 0, IsAlive() == false
// LostTower.Combatant.DiedOnce      → OnDied-Zähler (AddLambda auf native Delegate-Variante oder Test-UObject) nach zwei tödlichen Treffern == 1
// LostTower.Combatant.InitFromRow   → Row Crab-Werte → HP 18, ExperienceReward 8, DisplayName "Riesenkrabbe"
```

- [ ] **Step 2: Tests laufen lassen** – Expected: FAIL.
- [ ] **Step 3: Implementieren, Live Coding.**
- [ ] **Step 4: Tests laufen lassen** – Expected: PASS.
- [ ] **Step 5: `DT_Enemies` im Editor anlegen und befüllen.**
- [ ] **Step 6: Commit (Nutzer)** – `feat: combatant component and enemy data table`

---

### Task 7: Battle Arena und Battle Manager

**Files:**
- Modify: `Source/Prototype/Combat/LTBattleArena.cpp`, `Source/Prototype/Combat/LTBattleManager.cpp`
- Test: `Source/Prototype/Tests/LTCombatTests.cpp`

**Interfaces:**
- Consumes: Tasks 3–6.
- Produces:
  - `ALTBattleArena : AActor` mit `USceneComponent* HeroSpot`, `TArray<USceneComponent*> EnemySpots` (3 Stück: `EnemySpot0..2`), `UCameraComponent* BattleCamera`
  - `ALTBattleManager : AActor` (einmal pro Level platziert):
    - Config (`EditAnywhere`): `UDataTable* EnemyTable`, `UCurveTable* HeroGrowth`, `TSubclassOf<AActor> BattleEnemyClass` (muss `ULTCombatantComponent` haben), `TSubclassOf<UUserWidget> BattleHUDClass`, `float EnemyTurnDelay = 0.8f`, `float CameraBlendTime = 0.5f`, `float PostBattleImmunitySeconds = 3.0f`
    - `UFUNCTION(BlueprintCallable) bool StartBattle(APawn* Hero, const TArray<FName>& EnemyRows, ALTBattleArena* Arena, AActor* OverworldEnemy);` – `false`, wenn State ≠ Idle oder Immunität aktiv; sonst Hero-Transform merken, Held auf `HeroSpot`, Gegner an `EnemySpots` spawnen + `InitFromEnemyRow`, Queue füllen (Held Id 0, Gegner 1..n), View-Target auf Arena blenden, Input-Modus GameAndUI + Mauszeiger, HUD erzeugen, `OnBattleStarted`, nächster Zug
    - `UFUNCTION(BlueprintCallable) void SubmitAttack(ULTCombatantComponent* Target);` – nur in `PlayerTurn`
    - `UFUNCTION(BlueprintCallable) void SubmitDefend();` – setzt `bDefending` bis zum nächsten eigenen Zug des Helden
    - `UFUNCTION(BlueprintPure) TArray<ULTCombatantComponent*> GetTurnPreview(int32 Count) const;`
    - `UFUNCTION(BlueprintPure) TArray<ULTCombatantComponent*> GetLivingEnemies() const;`
    - `UFUNCTION(BlueprintPure) ULTCombatantComponent* GetHeroCombatant() const;`
    - `UFUNCTION(BlueprintPure) ELTBattleState GetState() const;`
    - `UFUNCTION(BlueprintPure) bool IsEncounterImmune() const;`
    - `UFUNCTION(BlueprintCallable) void FinishBattle();` – nach Sieg: gespawnte Gegner + `OverworldEnemy` zerstören, Held zurück an gemerkte Position, View-Target zurück, Input GameOnly, HUD entfernen, Immunität starten, State Idle. Nach Niederlage: aktuelles Level neu laden
    - Delegates (BlueprintAssignable): `OnBattleStarted()`, `OnTurnStarted(ULTCombatantComponent* Actor)`, `OnDamageDealt(ULTCombatantComponent* Target, int32 Amount)`, `OnBattleEnded(bool bVictory, int32 ExperienceGained, int32 LevelsGained)`
  - Ablauf nach jeder Aktion: `EvaluateOutcome` → bei Sieg EP-Summe der Gegner per `LTLeveling::AddExperience` auf Held, `OnBattleEnded(true, …)`; bei Niederlage `OnBattleEnded(false, 0, 0)`; sonst nächster Zug. Tote Gegner: `FLTTurnQueue::Remove`, Actor ausblenden.
  - Gegnerzug (M1): nach `EnemyTurnDelay` Angriff auf den Helden mit `PhysicalDamage(…, RollVariance(Stream))`.

- [ ] **Step 1: Failing Test `LostTower.Battle.ExperienceOnVictory`** – Pure Helper `int32 ALTBattleManager::SumExperience(const TArray<ULTCombatantComponent*>& Enemies)` (static, in Task 2 deklariert): Crab (8) + Goblin (7) → 15.
- [ ] **Step 2: Test laufen lassen** – Expected: FAIL.
- [ ] **Step 3: Arena- und Manager-Logik implementieren** (Live Coding; falls neue UPROPERTYs nötig sind → Voll-Build).
- [ ] **Step 4: Alle `LostTower`-Tests laufen lassen** – Expected: PASS.
- [ ] **Step 5: Commit (Nutzer)** – `feat: battle arena and battle manager flow`

---

### Task 8: Graybox-Level, Held und Gegner in der Welt

**Files (Editor):**
- Add Feature/Content Pack **Third Person** (Blueprint) → `/Game/ThirdPerson`, `/Game/Characters/Mannequins` (bleiben dort)
- Create: `/Game/LostTower/Maps/L_Graybox`
- Create: `/Game/LostTower/Characters/BP_Hero` (Child von `BP_ThirdPersonCharacter`, + `ULTCombatantComponent` Team Hero, DisplayName „Held“; BeginPlay: `ApplyLevelStats(Level 1, CT_HeroGrowth)` – dafür `UFUNCTION(BlueprintCallable)` Wrapper `ULTCombatantComponent::ApplyHeroLevel(int32 Level, UCurveTable* Growth)`, in Task 2 deklariert)
- Create: `/Game/LostTower/Characters/BP_OverworldEnemy` (Character, Mannequin, Variable `EnemyRows: TArray<FName>`, `Arena: ALTBattleArena*`; Capsule-Overlap mit `BP_Hero` → `BattleManager.StartBattle(...)`)
- Create: `/Game/LostTower/Characters/BP_BattleEnemy` (Actor, Mannequin-Mesh, `ULTCombatantComponent`; färbt Mesh mit `GrayboxColor` über `MI_GrayboxEnemy`)
- Create: `/Game/LostTower/Core/BP_LostTowerGameMode` (Default Pawn `BP_Hero`)
- Modify: `Config/DefaultEngine.ini` – `GameDefaultMap` und `EditorStartupMap` = `/Game/LostTower/Maps/L_Graybox.L_Graybox`; `GlobalDefaultGameMode` = `BP_LostTowerGameMode`

**Interfaces:**
- Consumes: Task 7 (`ALTBattleManager`, `ALTBattleArena`), Task 5 (`CT_HeroGrowth`), Task 6 (`DT_Enemies`).

Level-Aufbau: Bodenplatte 60×60 m, ein paar Wände/Rampen, PlayerStart, abseits (≥ 100 m) eine Arena-Plattform mit `ALTBattleArena`, ein `ALTBattleManager`. Zwei `BP_OverworldEnemy`: A = `[Crab]`, B = `[Goblin, Crab]`, ~5 m auseinander (für Review-Focus-Punkt 3).

- [ ] **Step 1: Assets und Level wie oben anlegen.**
- [ ] **Step 2: PIE-Check** – Held läuft/sprintet; Kontakt mit Gegner A → Kamera blendet zur Arena, 1 Gegner steht auf `EnemySpot0`, Held auf `HeroSpot`, Mauszeiger sichtbar.
- [ ] **Step 3: PIE-Check Doppelkontakt** – Kampf gegen A gewinnen (vorerst per Konsole/Debug oder nach Task 9); direkt danach in B laufen → innerhalb von 3 s startet kein Kampf, danach schon.
- [ ] **Step 4: Commit (Nutzer)** – `feat: graybox level with hero and overworld enemies`

---

### Task 9: Kampf-HUD, Sieg und Niederlage

**Files (Editor):**
- Create: `/Game/LostTower/UI/WBP_BattleHUD`
- Create: `/Game/LostTower/UI/WBP_DamageNumber`
- Modify: `BattleHUDClass` am platzierten `ALTBattleManager` = `WBP_BattleHUD`

**Interfaces:**
- Consumes: Task 7 – alle Delegates und BlueprintCallable-Funktionen des Managers (Manager-Referenz per `Get Actor Of Class` in `Event Construct`).

Inhalt `WBP_BattleHUD`:
- **Aktionsmenü** (nur sichtbar bei `PlayerTurn`): Angriff, Verteidigen, Technik (deaktiviert), Item (deaktiviert)
- **Zielauswahl** nach „Angriff“: Button pro `GetLivingEnemies()` mit Name + HP, Abbrechen-Button zurück zum Aktionsmenü
- **Zugleiste:** `GetTurnPreview(6)` als Namensreihe, aktualisiert bei `OnTurnStarted`
- **Heldenanzeige:** HP x/y und MP x/y
- **Kampflog-Zeile:** z. B. „Riesenkrabbe greift an – 7 Schaden“
- **Schadenszahlen:** `WBP_DamageNumber` bei `OnDamageDealt`, an Bildschirmposition des Ziels, steigt auf und blendet in 1 s aus
- **Siegpanel** bei `OnBattleEnded(true)`: „Sieg!“, „+X EP“, bei `LevelsGained > 0` „Level Up! Level N“ → Button „Weiter“ ruft `FinishBattle`
- **Niederlagepanel** bei `OnBattleEnded(false)`: „Niederlage“ → Button „Neu starten“ ruft `FinishBattle`

- [ ] **Step 1: Widgets bauen und verbinden.**
- [ ] **Step 2: PIE-Check Kampf gegen B (Goblin + Krabbe):**
  - Zugleiste zeigt Goblin (Speed 12) vor Held (10) vor Krabbe (6)
  - Angriff auf Goblin senkt seine HP, Schadenszahl erscheint
  - Goblin stirbt → verschwindet aus Zielauswahl **und** Zugleiste, kommt nicht mehr dran
  - Verteidigen → nächster Gegnertreffer etwa halbiert
  - Sieg → „+15 EP“; bei genug EP „Level Up!“; „Weiter“ → zurück in der Welt, Gegner B weg
- [ ] **Step 3: PIE-Check Niederlage:** Gegner-Stats in `DT_Enemies` temporär auf Strength 99 → Held stirbt, keine weiteren Gegnerzüge, Niederlagepanel, „Neu starten“ lädt Level neu. Werte zurücksetzen.
- [ ] **Step 4: Commit (Nutzer)** – `feat: battle HUD with victory and defeat`

---

### Task 10: Meilenstein-1-Abnahme

- [ ] **Step 1: Alle Tests** – `Automation RunTests LostTower` → nur `Result={Success}`.
- [ ] **Step 2: Kompletter Durchlauf in PIE:** Start → A besiegen → B besiegen → Level-Up auf 2 sichtbar (8 + 15 = 23 EP ≥ 20) → frei weiterlaufen, keine Fehler im Output Log (`LogScript`/`Error`).
- [ ] **Step 3: `Docs/GDD.md`-Zeitplan: Meilenstein 1 als erledigt markieren.**
- [ ] **Step 4: Commit + Push (Nutzer)** – `milestone: M1 combat prototype`
