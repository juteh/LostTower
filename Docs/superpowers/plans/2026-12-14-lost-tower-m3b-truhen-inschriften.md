# M3b Truhen & Inschriften Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Truhen mit gespeicherter Einmal-Beute, Inschriften mit Textbox und ein zentraler Interaktionshinweis im HUD.

**Architecture:** Reine Logik (Pager, Loot-Text) in testbaren Funktionen; ein `UWorldSubsystem` hält die Textbox, ein C++-Widget (`ULTExplorationHUD`) zeigt Hinweis + Textbox. Truhen-Zustand liegt im vorhandenen `ULTWorldStateSubsystem` und im `ULTSaveGame`.

**Tech Stack:** UE 5.9 C++ (Live Coding), UMG, Enhanced Input, Automation Tests (`Automation RunTests LostTower`), MCP/Python für Assets.

**Spec:** `Docs/superpowers/specs/2026-12-14-lost-tower-m3b-truhen-inschriften-design.md`

## Global Constraints

- Hinweis-Texte: „E – Öffnen“ (Truhe), „E – Lesen“ (Inschrift), „E – Rasten“ (Lagerfeuer, vorhanden).
- Fund-Text: „Gefunden: <Name> ×<n>, <Name>“ (×1 wird weggelassen), sortiert nach Id.
- Lagerfeuer-Rast setzt `OpenedChests` NICHT zurück.
- Nutzer-Assets in `/Game/Effects`, `/Game/Fog`, `/Game/Maps/L_Island` nur nach Rückfrage ändern (Ausnahme: BP_CampFire neu kompilieren, weil seine Basisklasse sich ändert).
- Neue Klassen erst nach einem vollständigen Rider-Build dauerhaft – vor Editor-Neustart Nutzer bitten.

## Review Focus

- E während offener Textbox darf nicht zusätzlich die Truhe/Inschrift erneut auslösen (Advance statt Interact).
- E im Kampf darf nichts tun.
- Bereits geöffnete Truhe: kein Hinweis, Interact ohne Wirkung (keine doppelte Beute).
- Truhe mit leerer Beute: öffnet, Text „Leer.“
- Neustart nach Niederlage: Truhen-Zustand = Speicherstand (offene, nach Speichern geöffnete Truhe wieder zu).

---

### Task 1: Textbox-Logik, Subsystem und Interaktions-Routing

**Files:**
- Create: `Source/Prototype/UI/LTTextBox.h/.cpp` (FLTTextPager, ULTTextBoxSubsystem)
- Modify: `Source/Prototype/World/LTInteractable.h/.cpp`
- Test: `Source/Prototype/Tests/LTWorldInteractTests.cpp` (namespace LTTestM3b)

**Interfaces:**
- Produces:
  - `struct FLTTextPager { void Open(const TArray<FText>&); bool Advance(); bool IsOpen() const; FText Current() const; bool HasMore() const; }` – Advance gibt true zurück, solange danach noch offen.
  - `ULTTextBoxSubsystem : UWorldSubsystem`: `void ShowPages(const TArray<FText>& Pages, APawn* Hero)`, `void Advance()`, `bool IsOpen() const`; Delegates `FLTOnTextPage OnPageChanged(FText Text, bool bHasMore)`, `FLTOnTextClosed OnClosed`. Leere Pages → nichts öffnen. Öffnen: `Controller->SetIgnoreMoveInput(true)`, Schließen: false.
  - `ULTInteractionLibrary::FindNearest(APawn*) -> AActor*` (BlueprintPure), `InteractNearest`: Textbox offen → Advance, true; BattleManager-State != Idle → false; sonst wie bisher.

- [ ] Step 1: Tests `LostTower.World.TextPager` – Open({A,B}): Current()==A, HasMore; Advance()==true, Current()==B, !HasMore; Advance()==false, !IsOpen. Open({}) → !IsOpen. Advance auf geschlossenem Pager → false.
- [ ] Step 2: Live Coding → Compile-Fehler (RED).
- [ ] Step 3: Implementieren.
- [ ] Step 4: Live Coding Success, `Automation RunTests LostTower` alle grün.

### Task 2: Truhen-Zustand, Speichern, Loot-Text, ALTChest

**Files:**
- Create: `Source/Prototype/World/LTChest.h/.cpp`
- Modify: `AI/LTDefeatedRegistry.h/.cpp` (OpenedChests), `Save/LTSave.h` (`TArray<FName> OpenedChests`)
- Test: `Tests/LTWorldInteractTests.cpp`

**Interfaces:**
- Consumes: `ULTTextBoxSubsystem::ShowPages` (Task 1).
- Produces:
  - `ULTWorldStateSubsystem`: `void MarkChestOpened(FName)`, `bool IsChestOpened(FName) const`; Save schreibt `OpenedChests`, `RestartFromLastSave` setzt sie aus dem Save; `ResetDefeatedEnemies` lässt sie unberührt.
  - `static FText ALTChest::FormatLoot(const TMap<FName,int32>& Loot, const UDataTable* Items, const UDataTable* Equipment)` – Namen aus `FLTItemRow::DisplayName` / `FLTEquipmentRow::DisplayName`, sonst Id; leer → „Leer.“
  - `ALTChest : AActor, ILTInteractable`: `Loot` (EditInstanceOnly), `ItemTable`/`EquipmentTable` (EditDefaultsOnly), Komponenten InteractRange (Sphere 200, Root), Base (Mesh), LidHinge (Scene), Lid (Mesh); `OpenLabel` „E – Öffnen“; `bool IsOpened() const`; `BlueprintImplementableEvent OnOpened(APawn*)`. Interact: einmalig Loot → Inventar, MarkChestOpened(GetFName()), ShowPages({FormatLoot}), Deckel auf (Tick nur während Animation, `LidOpenPitch` 100°, 0,4 s). BeginPlay: bereits offen → Deckel sofort offen. GetInteractText: offen → leer.
- [ ] Step 1: Tests `LostTower.World.FormatLoot` (Tabelle mit Potion→„Heiltrank“, Loot {Potion:2, Sword:1} ohne Sword-Zeile → „Gefunden: Heiltrank ×2, Sword“; leer → „Leer.“), `LostTower.World.ChestRegistry` (Registry Mark/Contains/ToArray/SetFrom für Truhen-Ids über `FLTDefeatedRegistry`).
- [ ] Step 2: RED (Compile).
- [ ] Step 3: Implementieren.
- [ ] Step 4: GREEN, Suite grün.

### Task 3: Inschrift, Lagerfeuer-Umbau, HUD-Widget, Assets, PIE

**Files:**
- Create: `World/LTInscription.h/.cpp`, `UI/LTExplorationHUD.h/.cpp`
- Modify: `World/LTCampfire.h/.cpp` (PromptText, Tick, FacingYaw, Overlap-Prompt entfernen; RestedLabel über Textbox), `Tests/LTSaveTests.cpp` (PromptFacesCamera entfernen)
- Assets: `/Game/LostTower/UI/WBP_ExplorationHUD`, `/Game/LostTower/World/BP_Chest`, `BP_Inscription`, BP_Hero BeginPlay erzeugt das HUD; L_Graybox: 2 Truhen (Heiltrank ×2; Eisenschwert-Id aus DT_Equipment), 1 Inschrift (2 Seiten).

**Interfaces:**
- `ALTInscription : AActor, ILTInteractable`: `Pages` (EditInstanceOnly, MultiLine), `ReadLabel` „E – Lesen“, Mesh + InteractRange.
- `ULTExplorationHUD : UUserWidget`: BindWidget `HintPanel`, `HintText`, `TextBoxPanel`, `TextBoxBody`, BindWidgetOptional `MoreIndicator`. NativeTick: Hinweis = `GetInteractText(FindNearest(Pawn))`, verborgen wenn leer, Textbox offen oder Kampf. Delegates des Subsystems füllen/verbergen die Textbox.
- [ ] Step 1: Code + Live Coding; Suite grün (ohne PromptFacesCamera).
- [ ] Step 2: Assets anlegen, BP_Campfire/BP_CampFire neu kompilieren, speichern.
- [ ] Step 3: PIE: Truhe per E (`Input.+key E`) → Inventar +2 Heiltrank, Textbox offen, Held bewegt sich nicht; E → zu; erneut E → nichts. Inschrift: 2 Seiten blättern. Lagerfeuer: Rast-Text in Textbox. Rasten, zweite Truhe öffnen, verlieren → zweite Truhe wieder zu, erste offen.
- [ ] Step 4: GDD/Ledger, Commit `feat: chests, inscriptions and interaction hint`.
