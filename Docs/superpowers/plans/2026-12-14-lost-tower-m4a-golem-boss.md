# M4a Golem-Boss Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Gewichtete Gegner-Aktionswahl (Angriff/Aufladen) und ein zweiphasiger Golem-Boss mit Wut, Schwächenwechsel und gesperrter Flucht.

**Architecture:** Neue Spalten in `FLTEnemyRow`; Entscheidungslogik als reine Funktion in `LTCombatMath` plus Zustand (`bCharging`, `bEnraged`) in `ULTCombatantComponent`; `ALTBattleManager` führt aus und meldet über `OnActionUsed`.

**Tech Stack:** UE 5.9 C++, Automation Tests (`LostTower.*`), DataTable DT_Enemies, Python/MCP für Assets.

**Spec:** `Docs/superpowers/specs/2026-12-14-lost-tower-m4a-golem-boss-design.md`

## Global Constraints

- Krabbe/Goblin: `SpecialChance` 0, `EnrageThreshold` 0 → Verhalten unverändert; bestehende 59 Tests bleiben grün.
- Header-/UPROPERTY-Änderungen → **ein** Rider-Build durch den Nutzer (Editor zu). Kein Live Coding neuer Reflexionsdaten.
- L_Island, `/Game/Effects`, `/Game/Fog` nicht anfassen. Golem nur in L_Graybox.
- Texte deutsch, über `NSLOCTEXT("LostTower", ...)`.
- Kein `git commit` durch Claude (Classifier blockt) – Commit-Nachricht an den Nutzer geben.

## Review Focus

- Wut durch Heldenangriff, Technik **und** Gruppenzauber (mehrere Treffer in einem Zug) → genau eine Wut-Meldung.
- Tödlicher Treffer, der von >50 % direkt auf 0 geht → keine Wut-Meldung.
- Aufladung läuft, Wut tritt ein → nächster Gegnerzug ist trotzdem der aufgeladene Schlag.
- Gegner mit `SpecialChance` 0 lädt nie auf (Stream-Wert egal).
- Kampfende während Aufladung → neuer Kampf startet ohne `bCharging` (frische Komponente; über Init zurücksetzen).

---

### Task 1: Daten & Entscheidungslogik

**Files:**
- Modify: `Source/Prototype/Combat/LTCombatTypes.h` (FLTEnemyRow, neues Enum)
- Modify: `Source/Prototype/Combat/LTCombatMath.h/.cpp`
- Modify: `Source/Prototype/Combat/LTCombatantComponent.h/.cpp`
- Test: `Source/Prototype/Tests/LTBossTests.cpp` (neu, namespace `LTTestM4a`, Flags wie LTTestM2)

**Interfaces:**
- Produces:
  - `UENUM(BlueprintType) enum class ELTEnemyAction : uint8 { Attack, Charge, ChargedStrike };`
  - `FLTEnemyRow`: `float SpecialChance = 0.f; float ChargeMultiplier = 2.f; float EnrageThreshold = 0.f; float EnrageStrengthBonus = 0.f; float EnrageSpecialChance = 0.f; ELTElement EnrageWeakness = None; ELTElement EnrageResistance = None;` (Kategorie "Boss" für die Wut-Felder, Kommentare deutsch)
  - `LTCombatMath::ChooseEnemyAction(float SpecialChance, float Roll) -> ELTEnemyAction` (Roll < SpecialChance → Charge, sonst Attack)
  - `LTCombatMath::ChargedDamage(int32 BaseDamage, float Multiplier) -> int32` = max(1, RoundToInt(Base*Mult))
  - `ULTCombatantComponent`: `bCharging`, `bEnraged` (BlueprintReadOnly), private Kopien der Boss-Felder; `ELTEnemyAction NextEnemyAction(float Roll)`; `bool TryEnrage()`; `float GetChargeMultiplier() const`. `InitFromEnemyRow` kopiert alle Felder und setzt `bCharging=bEnraged=false`.

- [ ] **Step 1: Tests schreiben** (`LTBossTests.cpp`)
  - `LostTower.Boss.ChooseAction`: (0.3, 0.29)→Charge; (0.3, 0.3)→Attack; (0, 0)→Attack; (1, 0.99)→Charge.
  - `LostTower.Boss.ChargedDamage`: (10, 2)→20; (5, 1.5)→8; (0, 2)→1.
  - `LostTower.Boss.ChargeCycle`: Row SpecialChance 0.5; NextEnemyAction(0.1)→Charge, bCharging true; NextEnemyAction(0.1)→ChargedStrike, bCharging false; NextEnemyAction(0.9)→Attack.
  - `LostTower.Boss.NoSpecialNeverCharges`: SpecialChance 0; 0.0 / 0.5 / 0.999 → Attack.
  - `LostTower.Boss.EnrageOnce`: MaxHP 100, Str 20, Threshold 0.5, Bonus 0.3, EnrageSpecialChance 0.6, Weakness Ice→EnrageWeakness Fire, Resistance Fire→EnrageResistance Ice. HP 51 → false; HP 50 → true, Str 26, Weakness Fire, Resistance Ice, bEnraged; erneut → false, Str bleibt 26; danach NextEnemyAction(0.55)→Charge.
  - `LostTower.Boss.EnrageNotWhenDeadOrDisabled`: HP 0 → false; Threshold 0 bei HP 1 → false.
  - `LostTower.Boss.ChargeSurvivesEnrage`: NextEnemyAction(0.0)→Charge, HP auf Schwelle, TryEnrage true, NextEnemyAction(0.99)→ChargedStrike.
  - `LostTower.Boss.InitResetsState`: nach Charge erneut InitFromEnemyRow → bCharging false, bEnraged false.
- [ ] **Step 2: Implementieren** (Felder, Enum, Funktionen wie oben; Stärke-Bonus = RoundToInt(Str*(1+Bonus))).
- [ ] **Step 3: weiter mit Task 2 ohne Build** (Build gebündelt nach Task 2).

### Task 2: BattleManager ausführen lassen

**Files:**
- Modify: `Source/Prototype/Combat/LTBattleManager.h/.cpp`

**Interfaces:**
- Consumes: Task 1 komplett.

- [ ] **Step 1:** `ExecuteEnemyTurn`: `Action = CurrentActor->NextEnemyAction(Stream.FRand())`.
  - Attack → `ResolveAttack` (unverändert).
  - Charge → `OnActionUsed(CurrentActor, "sammelt Kraft …")` (Key `ActionCharge`), kein Schaden.
  - ChargedStrike → `OnActionUsed(CurrentActor, "Wuchtschlag")` (Key `ActionChargedStrike`), Schaden = `ChargedDamage(PhysicalDamage(...), GetChargeMultiplier())`, `ApplyDamage` auf den Helden.
- [ ] **Step 2:** `ApplyDamage`: nach `ReceiveDamage`, wenn `Target->Team == Enemy && Target->IsAlive() && Target->TryEnrage()` → `OnActionUsed(Target, "gerät in Wut!")` (Key `ActionEnrage`). Reihenfolge: Wut-Prüfung vor dem Tod-Return.
- [ ] **Step 3:** Rider-Build durch Nutzer anfordern (Editor schließen). Danach `Automation RunTests LostTower` (FPS-Throttle aus/an).
  Expected: alle Tests grün, 59 alte + 8 neue = 67/67.
- [ ] **Step 4:** Commit-Vorschlag an Nutzer: `feat: weighted enemy actions, charge and enrage`.

### Task 3: Golem-Daten, Platzierung, PIE-Abnahme

**Files/Assets:** `DT_Enemies` (Zeile `Golem`), L_Graybox (Overworld-Gegner mit EnemyRows `[Golem]`), `Docs/GDD.md`.

- [ ] **Step 1:** Heldenwerte Level 8 aus der Growth-Curve lesen (Python) und Golem so setzen, dass Lv-8-Held ohne Verteidigen ≈ 4 Wuchtschläge überlebt und der Kampf ~8–12 Heldenzüge dauert. Ausgangswerte: DisplayName „Golem“, HP 260, Str 22, Mag 0, Def 12, Spd 8, XP 120, GrayboxColor (0.45,0.4,0.35), Weakness Ice, Resistance Fire, bBlocksFlee true, SpecialChance 0.25, ChargeMultiplier 2.0, EnrageThreshold 0.5, EnrageStrengthBonus 0.3, EnrageSpecialChance 0.45, EnrageWeakness Fire, EnrageResistance Ice. Abweichungen als Ruling ledgern.
- [ ] **Step 2:** Overworld-Gegner duplizieren (vorhandenes Krabben-Setup in L_Graybox als Vorlage), EnemyRows `[Golem]`, Position abseits des Starts, eigene Arena-Zuordnung wie Vorlage; Level speichern.
- [ ] **Step 3:** PIE-Abnahme (Held per Konsole/Python auf Lv 8 falls nötig): Flucht gesperrt; „sammelt Kraft …“ erscheint, nächster Golemzug „Wuchtschlag“ mit ~2× Schaden, verteidigt ~halbiert; unter 50 % einmal „gerät in Wut!“, danach Feuer ×2, Eis ×0,5. Krabbe greift weiter nur an.
- [ ] **Step 4:** GDD-Zeile „10.–15.01.“ um „✅ Boss-Mechanik (Golem, Graybox) *(erledigt am 14.12.2026)*“ ergänzen; Commit-Vorschlag `feat: golem boss data and graybox placement`.
