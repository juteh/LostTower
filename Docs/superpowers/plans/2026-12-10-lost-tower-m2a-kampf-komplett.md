# Lost Tower – M2a „Kampf komplett“ Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Alle Kampfaktionen aus dem GDD sind spielbar: Angriff, **Technik** (MP, Elemente Feuer/Eis/Blitz, Schwäche ×2 / Resistenz ×0,5, Einzel- und Gruppenziel, Freischaltung per Level), **Item** (Heiltrank, Manatrank; Wiederbelebungsfeder rettet automatisch), Verteidigen, **Flucht**.

**Architecture:** Neue Regeln als reine Funktionen (`LTCombatMath`, `LTTechniques`, `LTItems`) mit Automation Tests; Zustand in `ULTCombatantComponent` (MP, Element-Profil) und neuer `ULTInventoryComponent` am Helden; `ALTBattleManager` orchestriert und meldet per Delegates an das HUD. Daten in `DT_Techniques`, `DT_Items`, erweitertem `DT_Enemies`.

**Tech Stack:** UE 5.9, C++-Modul `Prototype`, UMG-Blueprints, Automation Tests, MCP-Editor-Tools.

**Spec:** `Docs/GDD.md` (Kampfsystem; Charakter & Fortschritt). Der Nutzer hat die Detailentscheidungen an Claude abgegeben; sie stehen in diesem Plan und gelten als Spec-Ergänzung.

## Global Constraints

- Alle M1-Konventionen gelten weiter (Präfix `LT`, Assets unter `/Game/LostTower/…`, Tests `LostTower.*`, UI-Texte Deutsch, Max-Level 10).
- **Git:** Claude darf committen, **nie pushen**. Ein Commit für den ganzen Block am Ende (Task 7), Body mit einer Zeile pro Task.
- **Ein einziger Voll-Build:** Alle neuen Header/UCLASS/USTRUCT/UPROPERTY/UFUNCTION und **alle** neuen Tests entstehen in Task 1 mit Stub-Rümpfen. Danach nur Rumpf-Änderungen per Live Coding. Braucht ein späterer Task doch eine Header-Änderung → als Ruling ledgern und Nutzer um zweiten Neustart bitten.
- Bestehende 19 Tests bleiben grün; `PhysicalDamage` bleibt unverändert.
- Gegner-KI bleibt in M2a „nur Angriff“ (gewichtete Spezialaktionen = Nicht-Ziel).

## Festgelegte Werte

**Elementmultiplikator:** Element `None` → 1,0 · Element == Schwäche → 2,0 · Element == Resistenz → 0,5.

**Technikschaden:** `Base = RoundToInt(AttackStat * 2 * Power) - Defense`; `Dmg = RoundToInt(Base * Variance * ElementMult)`; verteidigt `RoundToInt(Dmg * 0.5)`; Ergebnis mindestens 1. AttackStat = Strength (Physical) bzw. Magic (Magic).

**Fluchtchance:** `Clamp(0.5 + 0.05 * (HeroSpeed - FastestEnemySpeed), 0.2, 0.95)`; Erfolg wenn `Stream.FRand() < Chance`. Gesperrt, wenn ein Gegner `bBlocksFlee` hat.

`DT_Techniques` (Row: Name, Kind, Element, Power, MPCost, Scope, UnlockLevel):

| Row | DisplayName | Kind | Element | Power | MP | Scope | Lvl |
|---|---|---|---|---|---|---|---|
| Fireball | Feuerball | Magic | Fire | 1.5 | 3 | SingleEnemy | 1 |
| PowerStrike | Kraftschlag | Physical | None | 1.5 | 3 | SingleEnemy | 2 |
| IceShard | Eissplitter | Magic | Ice | 1.5 | 3 | SingleEnemy | 3 |
| Thunderbolt | Blitzschlag | Magic | Lightning | 1.5 | 4 | SingleEnemy | 4 |
| Whirlwind | Wirbelklinge | Physical | None | 0.8 | 6 | AllEnemies | 5 |
| FireStorm | Flammensturm | Magic | Fire | 1.2 | 10 | AllEnemies | 7 |
| ThunderStorm | Donnersturm | Magic | Lightning | 1.5 | 14 | AllEnemies | 9 |

`DT_Items` (Effect, Amount): Potion „Heiltrank“ RestoreHP 30 · Ether „Manatrank“ RestoreMP 15 · Feather „Wiederbelebungsfeder“ Revive 50 (= % MaxHP).

`DT_Enemies`: Crab Weakness Lightning · Goblin Weakness Fire · beide Resistance None, bBlocksFlee false.

Start-Inventar `BP_Hero`: Potion 3, Ether 1, Feather 1.

## Review Focus

1. **Technik ohne genug MP** → nicht wählbar (Button aus), `SubmitTechnique` ignoriert, MP unverändert, Zug nicht verbraucht. Test `Combatant.SpendMPInsufficient` (Task 3) + PIE (Task 5/6).
2. **Gruppenzauber tötet einen Gegner mitten in der Schleife** → übrige Gegner werden trotzdem getroffen, Toter verlässt Queue, Sieg erst wenn alle tot. PIE-Check Task 5.
3. **Heiltrank bei vollen HP / Manatrank bei vollem MP** → nicht wählbar, kein Item verbraucht. Test `Items.FullHPNoEffect` (Task 3) + `CanUseItem` (Task 5).
4. **Held stirbt mit Feder** → Feder weg, Held mit 50 % MaxHP, Kampf geht weiter; zweiter Tod ohne Feder → Niederlage. Heiltrank belebt keinen Toten. Tests `Items.ReviveOnlyDead`, `Items.HealNotDead` (Task 3) + PIE Task 5.
5. **Flucht** → gelungen: zurück in die Welt, Overworld-Gegner bleibt, Immunität aktiv, keine EP; misslungen: Zug verbraucht; `bBlocksFlee` → Button aus. Test `Combat.FleeChance` (Task 2) + PIE Task 5.

---

### Task 1: Header, Stubs, Tests – ein Voll-Build

**Files:**
- Modify: `Source/Prototype/Combat/LTCombatTypes.h`, `LTCombatMath.h/.cpp`, `LTCombatantComponent.h/.cpp`, `LTBattleManager.h/.cpp`
- Create: `Source/Prototype/Combat/LTTechniques.h/.cpp`, `Source/Prototype/Combat/LTItems.h/.cpp`, `Source/Prototype/Items/LTInventoryComponent.h/.cpp`
- Create: `Source/Prototype/Tests/LTCombatM2Tests.cpp` (eigener Helfer-Namespace `LTTestM2`, um Unity-Build-Kollisionen mit `LTTest` zu vermeiden)
- Create: `Content/LostTower/Combat/DT_Techniques.csv`, `Content/LostTower/Items/DT_Items.csv`

**Interfaces (Produces – alles hier deklariert, Rümpfe Stubs):**

`LTCombatTypes.h`:
- `UENUM(BlueprintType) enum class ELTElement : uint8 { None, Fire, Ice, Lightning };`
- `UENUM(BlueprintType) enum class ELTTechniqueKind : uint8 { Physical, Magic };`
- `UENUM(BlueprintType) enum class ELTTargetScope : uint8 { SingleEnemy, AllEnemies };`
- `UENUM(BlueprintType) enum class ELTItemEffect : uint8 { RestoreHP, RestoreMP, Revive };`
- `FLTEnemyRow` += `ELTElement Weakness = None; ELTElement Resistance = None; bool bBlocksFlee = false;`
- `USTRUCT(BlueprintType) struct FLTTechniqueRow : FTableRowBase { FText DisplayName; ELTTechniqueKind Kind; ELTElement Element; float Power = 1.f; int32 MPCost = 0; ELTTargetScope Scope; int32 UnlockLevel = 1; };`
- `USTRUCT(BlueprintType) struct FLTItemRow : FTableRowBase { FText DisplayName; ELTItemEffect Effect; int32 Amount = 0; };`

`LTCombatMath`:
- `float ElementMultiplier(ELTElement Attack, ELTElement Weakness, ELTElement Resistance)`
- `int32 TechniqueDamage(int32 AttackStat, int32 Defense, float Power, float ElementMult, bool bTargetDefending, float Variance)`
- `float FleeChance(int32 HeroSpeed, int32 FastestEnemySpeed)`

`LTTechniques` (Namespace):
- `TArray<FName> Available(const UDataTable& Table, int32 Level)` – Zeilen mit `UnlockLevel <= Level`, sortiert nach `UnlockLevel`, bei Gleichstand Tabellenreihenfolge.

`LTItems` (Namespace):
- `int32 Apply(FLTCombatStats& Stats, const FLTItemRow& Item)` – gibt die tatsächlich wiederhergestellte Menge zurück (0 = keine Wirkung). RestoreHP/RestoreMP nur bei HP > 0, gedeckelt auf Max. Revive nur bei HP == 0: `HP = Max(1, RoundToInt(MaxHP * Amount / 100.f))`.

`ULTCombatantComponent`:
- `UPROPERTY(EditAnywhere, BlueprintReadWrite) ELTElement Weakness, Resistance;` (aus `InitFromEnemyRow`)
- `DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLTOnManaChanged, int32, MP, int32, MaxMP);` `UPROPERTY(BlueprintAssignable) FLTOnManaChanged OnManaChanged;`
- `UFUNCTION(BlueprintCallable) bool SpendMP(int32 Cost);` – false (und keine Änderung) wenn `MP < Cost`; sonst abziehen + `OnManaChanged`.
- `UFUNCTION(BlueprintCallable) void BroadcastStats();` – feuert `OnHealthChanged` und `OnManaChanged`.

`ULTInventoryComponent` (`UCLASS(ClassGroup=(LostTower), meta=(BlueprintSpawnableComponent))`):
- `UPROPERTY(EditAnywhere, BlueprintReadOnly) TMap<FName, int32> Items;`
- `DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLTOnInventoryChanged);` `UPROPERTY(BlueprintAssignable) OnInventoryChanged;`
- `UFUNCTION(BlueprintPure) int32 GetCount(FName Item) const;`
- `UFUNCTION(BlueprintCallable) void AddItem(FName Item, int32 Count);` (Count ≤ 0 ignoriert)
- `UFUNCTION(BlueprintCallable) bool ConsumeItem(FName Item);` – false wenn Anzahl 0; Eintrag bei 0 entfernen.
- `UFUNCTION(BlueprintPure) TArray<FName> GetItemIds() const;` – alle mit Anzahl > 0, alphabetisch.

`ALTBattleManager`:
- `UPROPERTY(EditAnywhere, BlueprintReadOnly) TObjectPtr<UDataTable> TechniqueTable, ItemTable;`
- Delegates: `FLTOnActionUsed(ULTCombatantComponent* User, FText ActionName)`, `FLTOnElementHit(ULTCombatantComponent* Target, float Multiplier)`, `FLTOnHeroRevived()` – je `UPROPERTY(BlueprintAssignable)`: `OnActionUsed`, `OnElementHit`, `OnHeroRevived`.
- `UFUNCTION(BlueprintPure) TArray<FName> GetAvailableTechniques() const;`
- `UFUNCTION(BlueprintPure) bool CanUseTechnique(FName Technique) const;`
- `UFUNCTION(BlueprintCallable) void SubmitTechnique(FName Technique, ULTCombatantComponent* Target);` (Target bei AllEnemies ignoriert)
- `UFUNCTION(BlueprintPure) TArray<FName> GetBattleItems() const;` – Inventar-Ids mit Effekt RestoreHP/RestoreMP.
- `UFUNCTION(BlueprintPure) bool CanUseItem(FName Item) const;` – Anzahl > 0, Effekt RestoreHP/RestoreMP, und `LTItems::Apply` auf einer Kopie der Heldenwerte > 0.
- `UFUNCTION(BlueprintCallable) void SubmitItem(FName Item);`
- `UFUNCTION(BlueprintPure) bool CanFlee() const;`
- `UFUNCTION(BlueprintCallable) void SubmitFlee();`
- `UFUNCTION(BlueprintPure) FText GetTechniqueLabel(FName Technique) const;` / `FText GetItemLabel(FName Item) const;` – „Feuerball (3 MP)“ bzw. „Heiltrank x3“ für das HUD.

- [ ] **Step 1: Alle Deklarationen + Stub-Rümpfe schreiben** (`return 0;`, `return {};`, `return false;`, leere Funktionen).
- [ ] **Step 2: Tests in `LTCombatM2Tests.cpp` schreiben** (Werte = „Festgelegte Werte“):
  - `LostTower.Combat.ElementMultiplier`: (Fire, Fire, None)=2.0; (Fire, None, Fire)=0.5; (None, Fire, None)=1.0; (Ice, Fire, Lightning)=1.0.
  - `LostTower.Combat.TechniqueDamage`: (6,3,1.5,1.0,false,1.0)=15; (6,2,1.5,2.0,false,1.0)=32; (6,2,1.5,2.0,true,1.0)=16; (6,2,1.5,0.5,false,1.0)=8; (1,50,1.0,1.0,false,1.0)=1; (8,3,1.0,1.0,false,1.0) == `PhysicalDamage(8,3,false,1.0)`.
  - `LostTower.Combat.FleeChance`: (10,12)=0.4; (10,10)=0.5; (30,1)=0.95; (1,30)=0.2 (Toleranz 1e-4).
  - `LostTower.Techniques.AvailableByLevel`: transiente `UDataTable` (RowStruct `FLTTechniqueRow`) mit Fireball(1), PowerStrike(2), FireStorm(7) in Reihenfolge FireStorm, Fireball, PowerStrike → Level 1 = [Fireball]; Level 2 = [Fireball, PowerStrike]; Level 10 = [Fireball, PowerStrike, FireStorm].
  - `LostTower.Items.HealCapped`: HP 30/40, Potion 30 → Rückgabe 10, HP 40.
  - `LostTower.Items.FullHPNoEffect`: HP 40/40 → 0; MP 10/10 + Ether → 0.
  - `LostTower.Items.HealNotDead`: HP 0/40 + Potion → 0, HP bleibt 0.
  - `LostTower.Items.ReviveOnlyDead`: HP 0/52 + Feather 50 → Rückgabe 26, HP 26; HP 10/52 + Feather → 0.
  - `LostTower.Combatant.SpendMP`: MP 10 → SpendMP(3) true, MP 7.
  - `LostTower.Combatant.SpendMPInsufficient`: MP 2 → SpendMP(3) false, MP 2.
  - `LostTower.Combatant.InitElements`: Row Weakness Lightning, Resistance Ice → Komponente übernimmt beide.
  - `LostTower.Inventory.AddConsume`: Add(Potion,2) → GetCount 2; Consume true ×2 → dritte Consume false, GetCount 0, `GetItemIds()` leer.
  - `LostTower.Inventory.IdsSorted`: Add(Potion,1), Add(Ether,1), Add(Feather,0) → `GetItemIds()` == [Ether, Potion].
- [ ] **Step 3: CSVs schreiben** (`DT_Techniques.csv`, `DT_Items.csv`) mit den Tabellen oben; Enum-Spalten als Enumeratornamen.
- [ ] **Step 4: Nutzer schließt den Editor, baut `PrototypeEditor Win64 Development`, öffnet den Editor.** Expected: Build ohne Fehler.
- [ ] **Step 5: Alle `LostTower`-Tests laufen lassen.** Expected: die 19 M1-Tests `Success`; neue Tests `Fail` (RED), außer Fällen, die der Stub zufällig erfüllt (ledgern).

---

### Task 2: Elemente, Technikschaden, Fluchtchance

**Interfaces:** Consumes Task 1 `LTCombatMath`-Deklarationen. Produces die Formeln aus „Festgelegte Werte“.

- [ ] **Step 1: Rümpfe `ElementMultiplier`, `TechniqueDamage`, `FleeChance` implementieren; Live Coding.**
- [ ] **Step 2: Tests `LostTower.Combat.*` laufen lassen.** Expected: alle `Success`.

---

### Task 3: Techniken-Liste, Items, MP, Inventar

**Interfaces:** Consumes Task 1 (`LTTechniques`, `LTItems`, Combatant, Inventory). Produces die getesteten Bausteine für Task 4.

- [ ] **Step 1: `LTTechniques::Available`, `LTItems::Apply`, `SpendMP`, `BroadcastStats`, Element-Übernahme in `InitFromEnemyRow`, alle `ULTInventoryComponent`-Rümpfe implementieren; Live Coding.** `ConsumeItem`/`AddItem` feuern `OnInventoryChanged`.
- [ ] **Step 2: Tests `LostTower.Techniques.*`, `LostTower.Items.*`, `LostTower.Combatant.*`, `LostTower.Inventory.*` laufen lassen.** Expected: alle `Success`.

---

### Task 4: Daten-Assets und Verdrahtung

**Files (Editor):** `DT_Techniques` (`/Game/LostTower/Combat`), `DT_Items` (`/Game/LostTower/Items`) aus den CSVs; `DT_Enemies` (Weakness/Resistance/bBlocksFlee); `BP_Hero` + `ULTInventoryComponent` „Inventory“ mit Start-Inventar; `BattleManager` in `L_Graybox`: `TechniqueTable`, `ItemTable`.

- [ ] **Step 1: Data Tables importieren/anlegen, Werte setzen, speichern.**
- [ ] **Step 2: Prüfen per Python:** `DT_Techniques` 7 Zeilen, `DT_Items` 3 Zeilen, Crab.Weakness == Lightning, Goblin.Weakness == Fire, `BP_Hero`-CDO-Inventar {Potion:3, Ether:1, Feather:1}, Manager-Tabellen gesetzt. Expected: alles wahr.

---

### Task 5: Battle Manager – Technik, Item, Flucht, Feder

**Interfaces:** Consumes Tasks 1–4. Produces das Verhalten, das das HUD in Task 6 aufruft.

Verhalten (Live Coding, nur `.cpp`):
- Basis-Angriff und Gegnerangriff melden zusätzlich `OnActionUsed(User, „Angriff“)`.
- `SubmitTechnique`: nur in `PlayerTurn` und wenn `CanUseTechnique`; bei `SingleEnemy` muss Target ein lebender Gegner im Kampf sein. `SpendMP` → `OnActionUsed(Hero, DisplayName)` → je Ziel (Single bzw. Schnappschuss aller lebenden Gegner) Schaden über `TechniqueDamage` mit `ElementMultiplier(Technique.Element, Target.Weakness, Target.Resistance)`; `OnElementHit` nur bei Multiplikator ≠ 1; Tote verlassen Queue wie bisher (gemeinsamer Hilfsweg mit `ResolveAttack`). Danach `CheckOutcome`/`AdvanceTurn`.
- `SubmitItem`: nur in `PlayerTurn` und wenn `CanUseItem`; `ConsumeItem` → `LTItems::Apply` auf Heldenwerte → `BroadcastStats` → `OnActionUsed(Hero, DisplayName)` → `AdvanceTurn`.
- Feder: nach jedem Treffer auf den Helden, wenn HP == 0 und das Inventar ein Item mit Effekt Revive hat → `ConsumeItem`, `LTItems::Apply`, `BroadcastStats`, `OnHeroRevived` – **vor** `CheckOutcome`.
- `SubmitFlee`: nur in `PlayerTurn` und wenn `CanFlee`. Chance aus Held-Speed und schnellstem lebenden Gegner. Erfolg → `OnActionUsed(Hero, „Flucht gelungen“)` und Rückkehr in die Welt wie nach Sieg, aber Overworld-Gegner bleibt bestehen (gemeinsame Hilfsfunktion mit `FinishBattle`, Immunität gesetzt). Misserfolg → `OnActionUsed(Hero, „Flucht misslungen“)` → `AdvanceTurn`.
- Alle `MP`-Änderungen feuern `OnManaChanged`.

- [ ] **Step 1: Implementieren; Live Coding.**
- [ ] **Step 2: Alle `LostTower`-Tests.** Expected: alle `Success`.
- [ ] **Step 3: PIE per Python (Kampf B):** Feuerball auf Goblin → `OnElementHit` 2.0, MP 10→7; `SubmitTechnique` bei MP < Kosten → MP unverändert, State bleibt `PlayerTurn`; Held per Python auf Level 7 → `GetAvailableTechniques` enthält FireStorm; FireStorm trifft beide Gegner; Heiltrank bei vollen HP → `CanUseItem` false; nach Schaden → HP steigt, Potion-Anzahl −1; Held-HP per Python auf 1, Gegnertreffer → Feder verbraucht, HP 50 %, Kampf läuft; `SubmitFlee` mit Python-Seed bis Erfolg → State `Idle`, Overworld-Gegner existiert, `IsEncounterImmune` true. Expected: alles wie beschrieben.

---

### Task 6: Kampf-HUD – Technik, Item, Flucht

**Files (Editor):** `WBP_BattleHUD` (erweitern), `WBP_TargetButton` (Klick ruft HUD statt Manager), neu `WBP_ChoiceButton` (Label + `Id: Name` + Verweis auf HUD; Klick ruft `HUD.ChooseTechnique(Id)` bzw. `HUD.ChooseItem(Id)` je nach `Mode`).

Verhalten:
- Buttons **Technik**, **Item** aktiv; neuer Button **Flucht** (aus, wenn `CanFlee` false).
- Technik → Liste `GetAvailableTechniques` mit `GetTechniqueLabel`, Button aus wenn `CanUseTechnique` false; + Abbrechen. Single → Zielauswahl merkt sich `PendingTechnique`; Zielklick → `SubmitTechnique`, ohne Pending → `SubmitAttack`. AllEnemies → sofort `SubmitTechnique(Id, None)`.
- Item → Liste `GetBattleItems` mit `GetItemLabel`, aus wenn `CanUseItem` false; + Abbrechen.
- Log: `OnActionUsed` merkt `LastAction`; Schadenszeile „{User}: {Action} – {Target} {N} Schaden“, bei `OnElementHit` 2.0 Zusatz „ (Schwäche!)“, 0.5 „ (Resistenz)“; `OnHeroRevived` → „Die Wiederbelebungsfeder rettet den Helden!“.
- Held-MP aktualisiert über `OnManaChanged`.

- [ ] **Step 1: Widgets bauen, kompilieren, speichern.**
- [ ] **Step 2: PIE (Buttons per `OnClicked.Broadcast()`):** Technik-Menü zeigt „Feuerball (3 MP)“; Feuerball → Zielauswahl → Goblin-Treffer mit „(Schwäche!)“, MP-Anzeige 7/10; Item-Menü zeigt „Heiltrank x3“ (aus bei vollen HP); Abbrechen kehrt zurück; Flucht beendet den Kampf (ggf. mehrfach versuchen). Screenshot.

---

### Task 7: Abnahme und Commit

- [ ] **Step 1: Alle `LostTower`-Tests.** Expected: alle `Success`.
- [ ] **Step 2: PIE-Durchlauf ohne Hilfen:** Kampf A mit Technik, Kampf B mit Item; Output Log nach Marker ohne `Error`/`Warning`/`LogScript`.
- [ ] **Step 3: `Docs/GDD.md`:** im Zeitplan Zeile 21.–30.12. „Techniken & Elemente, Items“ als erledigt markieren (Rest des Blocks offen).
- [ ] **Step 4: Commit (Claude, kein Push):** `feat: complete combat actions (techniques, elements, items, flee)` mit Body je Task eine Zeile.
