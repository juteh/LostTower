# Lost Tower M2b – Ausrüstung & Pausenmenü Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Der Held kann 5 Ausrüstungsslots belegen (Werte wirken im Kampf) und in der Erkundung ein Pausenmenü mit Status, Ausrüstung, Items, Techniken und System öffnen.

**Architecture:** Reine Funktionen in `LTEquipment` (Bonus summieren/anwenden/formatieren) und `ULTMenuLibrary` (Texte, Item-Nutzung außerhalb des Kampfs). `ULTEquipmentComponent` am Helden verschiebt Teile zwischen Inventar und Slots und hält den angewendeten Bonus nach, damit Level-Ups (die die Basiswerte neu setzen) den Bonus nicht verlieren. Das Menü ist UMG (`WBP_PauseMenu`, `WBP_MenuEntry`), geöffnet über `IA_Pause` in `BP_Hero`.

**Tech Stack:** UE 5.9 C++ (Modul `Prototype`), Automation Tests, UMG, Enhanced Input, Data Tables.

**Spec:** `Docs/GDD.md` (Abschnitte „Charakter & Fortschritt“ → Ausrüstung, „UI“ → Pausenmenü)

## Global Constraints

- Ausrüstung: 5 Slots – Waffe, Schild, Helm, Rüstung, Accessoire; 2–3 Stufen pro Slot, ca. 12–15 Teile (Data Table). Sichtbare Socket-Meshes für Waffe/Schild **nicht** in diesem Plan (kommt mit MetaHuman/Assets).
- Wirtschaft: kein Gold, kein Händler – Beute aus Truhen und Drops (Truhen/Drops nicht in diesem Plan; Testbeute im Start-Inventar).
- Pausenmenü: Status · Ausrüstung · Items · Techniken · System (Speichern/Beenden). Speichern kommt mit dem Lagerfeuer-Block → hier sichtbar, aber deaktiviert.
- Eingabe Maus/Tastatur. Menü-Taste **Tab** (Esc beendet PIE).
- Tests im Namespace `LTTestM2b` (Unity-Build), Testnamen `LostTower.Equipment.*`, `LostTower.Menu.*`.
- Neue UCLASS/UPROPERTY nur in Task 1 (ein Voll-Build durch den Nutzer); danach nur Rümpfe per Live Coding.

## Werte

`DT_Equipment` (`Content/LostTower/Items/DT_Equipment.csv`, Spalten `---,DisplayName,Slot,Strength,Magic,Defense,Speed,MaxHP,MaxMP`):

| Id | Name | Slot | ST | MA | VE | GE | HP | MP |
|---|---|---|---|---|---|---|---|---|
| Driftwood | Treibholzknüppel | Weapon | 2 | | | | | |
| BronzeSword | Bronzeschwert | Weapon | 5 | | | | | |
| RuneBlade | Runenklinge | Weapon | 9 | 3 | | | | |
| WoodenShield | Holzschild | Shield | | | 2 | | | |
| BronzeShield | Bronzeschild | Shield | | | 4 | | | |
| TowerShield | Turmschild | Shield | | | 7 | -1 | | |
| LeatherCap | Lederkappe | Helmet | | | 1 | | 5 | |
| BronzeHelm | Bronzehelm | Helmet | | | 3 | | 10 | |
| ClothVest | Stoffweste | Armor | | | 1 | | | |
| LeatherArmor | Lederrüstung | Armor | | | 4 | | 10 | |
| ScaleMail | Schuppenpanzer | Armor | | | 7 | -1 | 20 | |
| ShellAmulet | Muschelamulett | Accessory | | | | | | 5 |
| FeatherRing | Federring | Accessory | | | | 2 | | |
| MageRing | Magierring | Accessory | | 4 | | | | 10 |

Start: `Equipped = {Armor: ClothVest}`; Inventar zusätzlich `Driftwood 1, BronzeSword 1, WoodenShield 1, LeatherCap 1, FeatherRing 1` (Testbeute bis Truhen existieren).

Texte: Slot-Labels „Waffe“, „Schild“, „Helm“, „Rüstung“, „Accessoire“. Bonus-Kürzel in fester Reihenfolge `ST, MA, VE, GE, HP, MP`, Format `"ST +5, MA +3"`, negative `"GE -1"`, kein Bonus → `"keine Boni"`. Equipment-Label `"{Name} ({Bonus})"`.

## Review Focus

1. **Level-Up mit angelegter Ausrüstung** → Bonus bleibt erhalten (Basis neu + Bonus), HP/MP steigen wie bisher. Test `Equipment.ResetAfterBaseChange` + PIE-Check Task 6.
2. **Teil mit MaxHP-Bonus ablegen bei vollen HP** → HP werden auf neues Maximum gekürzt, nie > MaxHP, nie 0. Test `Equipment.MaxHPRemovalClampsHP`.
3. **Tauschen im selben Slot** → altes Teil zurück ins Inventar, kein Teil verschwindet oder verdoppelt sich. Test `Equipment.EquipSwapReturnsOld`.
4. **Menü während des Kampfs / Kampf während des Menüs** → Tab im Kampf öffnet nichts; im Menü ist das Spiel pausiert (kein Gegnerkontakt). PIE Task 6.
5. **Ausrüstungs-Ids im Inventar** → tauchen im Kampf-Item-Menü und im Menü-Tab Items nicht auf. Test `Menu.ConsumableIdsSkipEquipment` + PIE.

---

### Task 1: Header, Stubs, Tests – ein Voll-Build

**Files:**
- Modify: `Source/Prototype/Combat/LTCombatTypes.h`, `Source/Prototype/Combat/LTCombatantComponent.cpp`, `Source/Prototype/Combat/LTBattleManager.cpp`
- Create: `Source/Prototype/Items/LTEquipment.h/.cpp`, `Source/Prototype/Items/LTEquipmentComponent.h/.cpp`, `Source/Prototype/UI/LTMenuLibrary.h/.cpp`, `Source/Prototype/Tests/LTEquipmentTests.cpp`, `Content/LostTower/Items/DT_Equipment.csv`

**Interfaces (Produces):**

`LTCombatTypes.h`:
- `UENUM(BlueprintType) enum class ELTEquipSlot : uint8 { Weapon, Shield, Helmet, Armor, Accessory };`
- `USTRUCT(BlueprintType) struct FLTStatBonus { int32 Strength=0, Magic=0, Defense=0, Speed=0, MaxHP=0, MaxMP=0; };` (alle `UPROPERTY(EditAnywhere, BlueprintReadWrite)`)
- `USTRUCT(BlueprintType) struct FLTEquipmentRow : FTableRowBase { FText DisplayName; ELTEquipSlot Slot = Weapon; int32 Strength, Magic, Defense, Speed, MaxHP, MaxMP (=0); FLTStatBonus ToBonus() const; };`

`Items/LTEquipment.h` (namespace `LTEquipment`, `PROTOTYPE_API`):
- `FLTStatBonus SumBonus(const UDataTable& Table, const TMap<ELTEquipSlot, FName>& Equipped);` – unbekannte Ids ignorieren
- `void AddBonus(FLTCombatStats& Stats, const FLTStatBonus& Bonus, int32 Sign);` – addiert Sign×Bonus auf ST/MA/VE/GE/MaxHP/MaxMP, **ohne** zu klemmen
- `void ClampVitals(FLTCombatStats& Stats);` – `HP = Min(HP, MaxHP)`, `MP = Clamp(MP, 0, MaxMP)`
- `FString FormatBonus(const FLTStatBonus& Bonus);`

`Items/LTEquipmentComponent.h` (`UCLASS(ClassGroup=(LostTower), meta=(BlueprintSpawnableComponent))`):
- `UPROPERTY(EditAnywhere, BlueprintReadOnly) TObjectPtr<UDataTable> EquipmentTable;`
- `UPROPERTY(EditAnywhere, BlueprintReadOnly) TMap<ELTEquipSlot, FName> Equipped;`
- `UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly) FLTStatBonus AppliedBonus;`
- `UPROPERTY(BlueprintAssignable) FLTOnEquipmentChanged OnEquipmentChanged;` (`DECLARE_DYNAMIC_MULTICAST_DELEGATE`)
- BP: `UFUNCTION(BlueprintCallable) bool Equip(FName Item);` · `bool Unequip(ELTEquipSlot Slot);` · `UFUNCTION(BlueprintPure) FName GetEquipped(ELTEquipSlot Slot) const;` · `TArray<FName> GetOwnedForSlot(ELTEquipSlot Slot) const;` · `FText GetEquipmentLabel(FName Item) const;` · `UFUNCTION(BlueprintCallable) void RefreshBonus();`
- C++ (testbar ohne Owner): `bool EquipWith(FName Item, ULTInventoryComponent& Inventory, ULTCombatantComponent& Combatant);` · `bool UnequipWith(ELTEquipSlot Slot, ULTInventoryComponent& Inventory, ULTCombatantComponent& Combatant);` · `void RefreshBonusOn(ULTCombatantComponent& Combatant);` · `void RemoveAppliedBonusFrom(ULTCombatantComponent& Combatant);` · `void ResetAppliedBonusOn(ULTCombatantComponent& Combatant);` · `TArray<FName> GetOwnedForSlotIn(ELTEquipSlot Slot, const ULTInventoryComponent& Inventory) const;`
- BP-Varianten holen Inventar/Combatant per `GetOwner()->FindComponentByClass`; `BeginPlay` ruft `RefreshBonus()`.

`UI/LTMenuLibrary.h` (`UCLASS() class ULTMenuLibrary : public UBlueprintFunctionLibrary`, alle `UFUNCTION(BlueprintPure/BlueprintCallable, Category="LostTower|Menu")`, static):
- `FText FormatStatus(const FLTCombatStats& Stats);`
- `FText GetSlotLabel(ELTEquipSlot Slot);` · `TArray<ELTEquipSlot> GetAllSlots();`
- `FText FormatKnownTechniques(const UDataTable* Techniques, int32 Level);` – Zeilen `"{Name} ({MP} MP)"` in Freischalt-Reihenfolge, `\n`-getrennt, leer → `"Noch keine Techniken"`
- `TArray<FName> GetConsumableIds(const UDataTable* Items, const ULTInventoryComponent* Inventory);` – Inventar-Ids, die in `Items` existieren (alphabetisch)
- `FText GetItemLabel(const UDataTable* Items, FName Item, const ULTInventoryComponent* Inventory);` – `"{Name} x{Anzahl}"`
- `bool CanUseItemOn(const UDataTable* Items, FName Item, const ULTInventoryComponent* Inventory, const ULTCombatantComponent* Target);`
- `bool UseItemOn(const UDataTable* Items, FName Item, ULTInventoryComponent* Inventory, ULTCombatantComponent* Target);` – nur wenn `CanUseItemOn`; verbraucht, `LTItems::Apply`, `BroadcastStats`

Hooks (in Task 3 mit Rumpf):
- `ULTCombatantComponent::ApplyHeroLevel`: nach `ApplyLevelStats` → `Equipment->ResetAppliedBonusOn(*this)`, falls Owner eine `ULTEquipmentComponent` hat.
- `ALTBattleManager::CheckOutcome`: um `LTLeveling::AddExperience` → vorher `RemoveAppliedBonusFrom(*Hero)`, nachher `RefreshBonusOn(*Hero)`.

- [ ] **Step 1: Header + Stubs** (Rückgabe `false`/leer/`FText::GetEmpty()`), Tests aus Task 2–4 in `LTEquipmentTests.cpp` schreiben, CSV anlegen.
- [ ] **Step 2: Nutzer: Editor schließen, `PrototypeEditor Win64 Development` bauen, Editor öffnen.** Expected: Build ok.
- [ ] **Step 3: Tests laufen lassen.** Expected: neue Tests FAIL, alte 32 Success.

### Task 2: LTEquipment-Mathe

**Interfaces:** Consumes Task 1 · Produces Rümpfe `LTEquipment::*`.

Tests (`LostTower.Equipment.*`):
- `SumBonus`: Tabelle mit BronzeSword (ST 5) + MageRing (MA 4, MP 10); Equipped {Weapon: BronzeSword, Accessory: MageRing, Shield: "Missing"} → `{ST 5, MA 4, MaxMP 10}`.
- `AddRemoveRoundtrip`: Stats {ST 10, MaxHP 40, HP 40} +ScaleMail-Bonus (VE 7, GE -1, HP 20) dann −1 → exakt Ausgangswerte (HP 40, MaxHP 40).
- `ClampVitals`: HP 50/MaxHP 40 → 40; MP 12/MaxMP 10 → 10; HP 5 bleibt 5.
- `FormatBonus`: RuneBlade → `"ST +9, MA +3"`; ScaleMail → `"VE +7, GE -1, HP +20"`; leer → `"keine Boni"`.

- [ ] **Step 1: Tests FAIL bestätigen** (aus Task 1).
- [ ] **Step 2: Rümpfe implementieren, Live Coding.**
- [ ] **Step 3: Tests.** Expected: 4/4 Success.

### Task 3: Equipment-Komponente + Level-Up-Hooks

**Interfaces:** Consumes `LTEquipment::*`, `ULTInventoryComponent::{GetCount, AddItem, ConsumeItem, GetItemIds}`, `ULTCombatantComponent::{Stats, BroadcastStats}` · Produces Rümpfe `ULTEquipmentComponent`, Hooks.

Verhalten: `EquipWith` – Row muss existieren und Inventar-Anzahl > 0; altes Teil im Slot → `AddItem(old, 1)`; neues → `ConsumeItem`; `Equipped[Slot] = Item`; `RefreshBonusOn`; `OnEquipmentChanged`. `UnequipWith` – leerer Slot → false; sonst zurück ins Inventar, Slot entfernen, Refresh, Event. `RefreshBonusOn` – `AddBonus(-Applied)`, `AddBonus(+Sum)`, `ClampVitals`, `AppliedBonus = Sum`, `BroadcastStats`. `RemoveAppliedBonusFrom` – `AddBonus(-Applied)`, `AppliedBonus = {}` (kein Klemmen). `ResetAppliedBonusOn` – `AppliedBonus = {}` ohne Abzug, dann `RefreshBonusOn`.

Tests (`NewObject`-Komponenten, Tabelle wie Task 2 + Driftwood, ScaleMail; Basis-Stats ST 10, VE 5, GE 8, MaxHP 40, HP 40):
- `EquipMovesFromInventory`: Inventar BronzeSword 1 → `EquipWith` true, Anzahl 0, `Equipped[Weapon]==BronzeSword`, ST 15.
- `EquipSwapReturnsOld`: Driftwood angelegt (ST 12), BronzeSword 1 im Inventar → Equip → Driftwood-Anzahl 1, BronzeSword 0, ST 15.
- `EquipNotOwnedFails`: Inventar leer → false, ST 10, Slot leer.
- `EquipUnknownIdFails`: Inventar Potion 1 → `EquipWith("Potion")` false, Potion bleibt 1.
- `UnequipReturnsToInventory`: nach Equip BronzeSword → Unequip(Weapon) true, Anzahl 1, ST 10; erneut Unequip → false.
- `MaxHPRemovalClampsHP`: ScaleMail angelegt → MaxHP 60; HP auf 60 setzen → Unequip(Armor) → MaxHP 40, HP 40, GE 8.
- `ResetAfterBaseChange`: BronzeSword angelegt (ST 15) → Stats-Basis neu setzen (ST 11, wie nach Level-Up) → `ResetAppliedBonusOn` → ST 16, `AppliedBonus.Strength == 5`.

- [ ] **Step 1: Tests FAIL bestätigen.**
- [ ] **Step 2: Rümpfe + Hooks in `ApplyHeroLevel` und `CheckOutcome`, Live Coding.**
- [ ] **Step 3: Tests.** Expected: 7/7 Success, alle älteren weiter Success.

### Task 4: Menü-Bibliothek

**Interfaces:** Consumes `LTTechniques::Available`, `LTItems::Apply`, Inventar · Produces Rümpfe `ULTMenuLibrary`. `ALTBattleManager::GetItemLabel` nutzt danach `ULTMenuLibrary::GetItemLabel` (DRY).

Tests (`LostTower.Menu.*`):
- `FormatStatus`: {L 3, EP 120, HP 35/50, MP 8/14, ST 12, MA 9, VE 6, GE 10} → `"Level 3\nEP 120\nHP 35/50\nMP 8/14\nStärke 12\nMagie 9\nVerteidigung 6\nGeschwindigkeit 10"`.
- `SlotLabels`: `GetAllSlots()` = 5 Slots in Enum-Reihenfolge; Labels `Waffe, Schild, Helm, Rüstung, Accessoire`.
- `FormatKnownTechniques`: Tabelle Fireball(L1, Feuerball, 3) + PowerStrike(L2, Kraftschlag, 3) → L1 `"Feuerball (3 MP)"`, L2 `"Feuerball (3 MP)\nKraftschlag (3 MP)"`, L0 `"Noch keine Techniken"`.
- `ConsumableIdsSkipEquipment`: Inventar {Potion 2, BronzeSword 1, Ether 1} + Item-Tabelle Potion/Ether → `[Ether, Potion]`.
- `UseItemOn`: Potion (RestoreHP 30), Held HP 10/40 → true, HP 40, Anzahl 2→1; danach (volle HP) `CanUseItemOn` false, `UseItemOn` false, Anzahl bleibt 1.

- [ ] **Step 1: Tests FAIL bestätigen.**
- [ ] **Step 2: Rümpfe, Live Coding.**
- [ ] **Step 3: Tests.** Expected: 5/5 Success, Suite grün.

### Task 5: Daten und Held

**Files (Editor):** `DT_Equipment` (Import aus CSV, Struct `/Script/Prototype.LTEquipmentRow`), `BP_Hero` (Komponente `Equipment`, `EquipmentTable = DT_Equipment`, Start-Equipped/Inventar laut Werte), `Content/LostTower/Input/IA_Pause` (Bool, `bTriggerWhenPaused = true`), Mapping **Tab** → `IA_Pause` in `IMC_Default`.

- [ ] **Step 1: Assets anlegen und speichern.**
- [ ] **Step 2: PIE per Python:** Held hat `Equipped[Armor]=ClothVest`, VE = Basis+1; `Equip("BronzeSword")` → ST +5; Kampf starten → Item-Menü zeigt nur Heiltrank/Manatrank. Expected wie beschrieben.

### Task 6: Pausenmenü

**Files (Editor):** neu `WBP_MenuEntry` (Button + `LabelText`; Variablen `Label: Text`, `Usable: bool`, `Kind: int`, `Id: Name`, `Slot: ELTEquipSlot`, `Menu: WBP_PauseMenu`; Klick → `Menu.ChosenKind/ChosenId/ChosenSlot` setzen, `Menu.ChooseEntry()`), neu `WBP_PauseMenu`, `BP_Hero` (IA_Pause).

Kinds: `0` Slot · `1` Teil anlegen · `2` Ablegen · `3` Item benutzen · `4` Spiel beenden.

Verhalten:
- `BP_Hero` IA_Pause Started: Menü offen → schließen (RemoveFromParent, `SetGamePaused(false)`, InputMode GameOnly, Cursor aus). Sonst nur wenn `BattleManager.GetState() == Idle`: erzeugen, Viewport, `SetGamePaused(true)`, InputMode GameAndUI, Cursor an.
- Linke Spalte Buttons Status · Ausrüstung · Items · Techniken · System · Schließen; rechts `TitleText`, `EntryList` (VerticalBox), `DetailText`.
- Status: `DetailText = FormatStatus(Held.Stats)`, Liste leer.
- Ausrüstung: je Slot Eintrag `"{SlotLabel}: {GetEquipmentLabel(Equipped) | –}"` (Kind 0). Slot gewählt → „Ablegen“ (Kind 2, aus wenn leer) + `GetOwnedForSlot` mit `GetEquipmentLabel` (Kind 1). Nach Anlegen/Ablegen zurück zur Slot-Übersicht; `DetailText` zeigt immer `FormatStatus`.
- Items: `GetConsumableIds` mit `GetItemLabel`, aus wenn `CanUseItemOn` false; Klick → `UseItemOn`, Liste + Status neu.
- Techniken: `DetailText = FormatKnownTechniques(Manager.TechniqueTable, Level)`.
- System: „Speichern (am Lagerfeuer)“ aus; „Spiel beenden“ (Kind 4) → `QuitGame`.

- [ ] **Step 1: Widgets + BP_Hero bauen, kompilieren, speichern.**
- [ ] **Step 2: PIE (Klicks per `OnClicked.Broadcast()`, StopPIE separat):** Tab öffnet Menü, Spiel pausiert; Ausrüstung → Waffe → Bronzeschwert anlegen → Status ST +5; Ablegen → zurück; Items: Heiltrank aus bei vollen HP; Techniken zeigt „Feuerball (3 MP)“; erneut Tab schließt; im Kampf öffnet Tab nichts; Kampf mit angelegtem Schwert gewinnen bis Level-Up → ST = neue Basis + 5. Screenshot.

### Task 7: Abnahme und Commit

- [ ] **Step 1: Alle `LostTower`-Tests.** Expected: alle Success.
- [ ] **Step 2: PIE-Durchlauf nach Log-Marker ohne `Error`/`Warning`/`LogScript`.**
- [ ] **Step 3: `Docs/GDD.md`:** Zeile 21.–30.12. „Inventar/Ausrüstung, Pausenmenü“ als erledigt markieren (BT bleibt offen).
- [ ] **Step 4: Commit (Claude, kein Push):** `feat: equipment and pause menu` mit Body je Task eine Zeile.
- [ ] **Step 5: Hinweis an Nutzer:** einmal Voll-Build, damit die Live-Coding-Rümpfe dauerhaft in der DLL sind.
