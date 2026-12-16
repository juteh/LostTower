# M5a Zonen-Graybox Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Die Insel als vier durchspielbare Graybox-Maps (`L_Bay` → `L_Jungle` → `L_Mountain` → `L_TowerHall`) mit Zonen-Toren in beide Richtungen, Heldenzustand über Map-Wechsel, map-eindeutigen Welt-Ids und Zonennamen-Einblendung.

**Architecture:** Map-Wechsel per `OpenLevel` mit Option `Portal=<Tag>`; der Engine-Standard (`AGameModeBase::FindPlayerStart` → `APlayerStart::PlayerStartTag`) wählt den Ankunftspunkt. Der Heldenzustand reist als `FLTHeroSave` im vorhandenen `ULTWorldStateSubsystem` (GameInstance, überlebt `OpenLevel`) und wird beim `OnWorldBeginPlay` mit derselben `LTSave::ApplyHero`-Logik wie beim Laden angewendet. Welt-Ids bekommen den Map-Namen als Präfix. Die Maps werden per MCP/Python als Graybox aus LevelPrototyping-Meshes gebaut; Landscape, Materialien und Dressing folgen in eigenen Plänen.

**Tech Stack:** UE 5.9 C++ (Live Coding; neue UCLASSes brauchen einen Full Build durch den Nutzer), UMG, Automation Tests (`Automation RunTests LostTower`), MCP/Python für Maps und Assets.

**Spec:** `Docs/GDD.md`, Abschnitt „Welt & Erkundung“ (Stand 16.12.2026)

## Global Constraints

- Map-Namen exakt: `L_Bay`, `L_Jungle`, `L_Mountain`, `L_TowerHall` in `/Game/LostTower/Maps`.
- Ankunfts-Tags exakt: `FromBay`, `FromJungle`, `FromMountain` (Richtung = woher man kommt). Map-Start ohne Portal nutzt den PlayerStart ohne Tag (`L_Bay`: Aufwachen am Wrack).
- Welt-Id-Format: `<MapName>.<ActorName>`, z. B. `L_Bay.BP_Chest_C_1`, MapName ohne PIE-Präfix.
- Zonennamen exakt: „Die Bucht“, „Der Dschungel“, „Das Gebirge“, „Die Turmhalle“. Einblendung 3 s.
- Turmhalle ist Einbahnstraße: in `L_TowerHall` gibt es kein Tor zurück.
- Vor jedem Tor (beide Seiten, außer Turmhallen-Innenseite) steht ein Lagerfeuer in Sichtweite.
- Genau ein `ALTBattleArena` und ein `ALTBattleManager` pro Map (`BP_OverworldEnemy` sucht die Arena per `GetActorOfClass`, `RestoreHero` den Manager).
- Inhalt pro Zone (Startwert): Bucht 3–4 Gegnergruppen (schwach), 2–3 Truhen, 2 Inschriften, 2 Lagerfeuer · Dschungel/Gebirge je 6–7 Gruppen + 1 optionaler Elite, 3–4 Truhen, 2–3 Inschriften, 2 Lagerfeuer · Turmhalle: Vorraum mit 1 Lagerfeuer + 1 Inschrift, dann Boss.
- Jede Außenzone: Hauptpfad + 1–2 optionale Schleifen, die nur an **einer** Stelle am Hauptpfad hängen. Ziel-Spielzeit je Außenzone ~9 Min., Turmhalle ~3 Min.
- Turm-Platzhalter (hoher Zylinder) aus jeder Außenzone sichtbar; Pfade/Lichtungen darauf ausrichten.
- `L_Island` und `L_Graybox` nicht verändern (Testwiese, Nutzer-Arbeit). Licht-/Wasser-Setup darf aus `L_Island` **kopiert** werden.
- Inschriften-Texte sind Platzhalter der Form „[Inschrift <Map> <n> – Text folgt]“; die Geschichte schreibt der Nutzer.
- Vor Task 1: Der Arbeitsbaum hat uncommittete Nutzer-Änderungen (u. a. `LTOverworldEnemyComponent.cpp`, `BP_OverworldEnemy`, `L_Island`). Nutzer committen lassen, bevor diese Dateien angefasst werden.
- Neue UCLASSes (`ALTZoneGate`, `ALTZoneInfo`) und neue UPROPERTYs → einmal gebündelt Full Build durch den Nutzer nach Task 4 anfordern (Claude endet mit dem Editor), mit Fortsetzungsnachricht.

## Review Focus

- Ankunftspunkt liegt im Trigger des Rückweg-Tors → sofortige Endlosschleife zwischen zwei Maps. Erwartung: Ankunft immer außerhalb aller Tor-Trigger; zusätzlich ignoriert das Tor Überlappungen in den ersten 1,0 s nach BeginPlay (Task 3).
- Tor wird während eines Kampfs oder einer offenen Textbox berührt (z. B. Gegner verfolgt den Helden bis ans Tor). Erwartung: kein Map-Wechsel während Kampf; Kampf startet normal (Task 3).
- Niederlage nach einem Map-Wechsel mit Spielstand in einer anderen Map. Erwartung: Neustart in der Map des Lagerfeuers mit gespeichertem Zustand, nicht mit dem Reisezustand (Task 2: `PendingRestore` hat Vorrang, `PendingTravel` wird verworfen).
- Alte Spielstände mit Ids ohne Präfix. Erwartung: kein Absturz; Truhen/Gegner erscheinen frisch, Lagerfeuer-Respawn fällt auf PlayerStart zurück (Task 1, im Commit-Text als bekannte Folge nennen).
- Map ohne `ALTZoneInfo` (z. B. `L_Island`). Erwartung: keine Einblendung, kein Fehler (Task 4).

---

### Task 1: Map-eindeutige Welt-Ids

**Files:**
- Create: `Source/LostTower/Public/Save/LTWorldIds.h`, `Source/LostTower/Private/Save/LTWorldIds.cpp`
- Modify: `Source/LostTower/Private/AI/LTOverworldEnemyComponent.cpp:20`, `Source/LostTower/Private/World/LTCampfire.cpp:58`, `Source/LostTower/Private/World/LTChest.cpp:76,105`, `Source/LostTower/Private/Save/LTWorldStateSubsystem.cpp:126`, Doku-Kommentar an `FLTIdSet` in `Public/Save/LTWorldStateSubsystem.h`
- Test: `Source/LostTower/Private/Tests/LTZoneTests.cpp` (neu, namespace `LTTestM5a`)

**Interfaces:**
- Produces:
  - `namespace LTWorldIds { LOSTTOWER_API FName MakeId(FStringView MapName, FName ActorName); LOSTTOWER_API FName ForActor(const AActor& Actor); }`
  - `ForActor` = `MakeId(UGameplayStatics::GetCurrentLevelName(&Actor, /*bRemovePrefixString*/ true), Actor.GetFName())`

- [ ] **Step 1: Failing test** `LostTower.Zone.WorldIdFormat`:
  - `MakeId(TEXT("L_Bay"), "BP_Chest_C_1") == FName("L_Bay.BP_Chest_C_1")`
  - `MakeId(TEXT("L_Bay"), "BP_Chest_C_1") != MakeId(TEXT("L_Jungle"), "BP_Chest_C_1")`
  - `MakeId(TEXT(""), "X") == FName("X")` (ohne Map kein Punkt-Präfix)
- [ ] **Step 2:** Live Coding, `Automation RunTests LostTower.Zone` → FAIL (Symbol fehlt / Compile-Fehler).
- [ ] **Step 3:** `LTWorldIds` implementieren, alle vier Aufrufstellen auf `LTWorldIds::ForActor(*Actor)` umstellen (Campfire-Vergleich in `RestoreHero` ebenfalls über `ForActor`).
- [ ] **Step 4:** `Automation RunTests LostTower` → alle PASS (bestehende Save-/AI-Tests unverändert grün).
- [ ] **Step 5:** PIE in `L_Island`: Truhe öffnen, rasten, Niederlage provozieren → Truhe bleibt offen, Respawn am Lagerfeuer.
- [ ] **Step 6: Commit** `feat: prefix world state ids with map name` (Body: alte Spielstände erkennen Truhen/Gegner/Lagerfeuer nicht mehr).

### Task 2: Heldenzustand über Map-Wechsel

**Files:**
- Modify: `Source/LostTower/Public/Save/LTWorldStateSubsystem.h`, `Source/LostTower/Private/Save/LTWorldStateSubsystem.cpp`
- Test: `Source/LostTower/Private/Tests/LTZoneTests.cpp`

**Interfaces:**
- Consumes: `LTSave::CaptureHero`, `LTSave::ApplyHero` (vorhanden)
- Produces:
  - `namespace LTTravel { LOSTTOWER_API FString MakeOptions(FName ArrivalTag); }` → `"Portal=FromBay"`, bei `NAME_None` → `""`
  - `UFUNCTION(BlueprintCallable) bool ULTWorldStateSubsystem::TravelToZone(APawn* Hero, TSoftObjectPtr<UWorld> TargetMap, FName ArrivalTag);` – false ohne Held/Komponenten oder bei leerer `TargetMap`; sonst Held erfassen in `TOptional<FLTHeroSave> PendingTravel`, dann `UGameplayStatics::OpenLevelBySoftObjectPtr(Hero, TargetMap, true, LTTravel::MakeOptions(ArrivalTag))`
  - `UFUNCTION(BlueprintPure) bool IsTravelling() const` – true, solange `PendingTravel` gesetzt ist
  - Beim `OnWorldBeginPlay`: hat `PendingRestore` → wie bisher (und `PendingTravel` verwerfen); sonst hat `PendingTravel` → `ApplyHero` auf den Spieler-Pawn **ohne** Teleport (Position kommt vom PlayerStart), dann zurücksetzen. Gemeinsamen Teil von `RestoreHero` als private `bool ApplyHeroSave(UWorld&, const FLTHeroSave&)` herausziehen.

- [ ] **Step 1: Failing tests**
  - `LostTower.Zone.TravelOptions`: `MakeOptions("FromBay") == "Portal=FromBay"`, `MakeOptions(NAME_None) == ""`
  - `LostTower.Zone.TravelRejectsInvalid`: Subsystem via `NewObject`, `TravelToZone(nullptr, {}, "FromBay") == false`, `IsTravelling() == false`
- [ ] **Step 2:** Tests laufen lassen → FAIL.
- [ ] **Step 3:** Implementieren wie unter Interfaces.
- [ ] **Step 4:** `Automation RunTests LostTower` → alle PASS.
- [ ] **Step 5: Commit** `feat: carry hero state across zone travel`

### Task 3: Zonen-Tor `ALTZoneGate`

**Files:**
- Create: `Source/LostTower/Public/World/LTZoneGate.h`, `Source/LostTower/Private/World/LTZoneGate.cpp`
- Test: `Source/LostTower/Private/Tests/LTZoneTests.cpp`

**Interfaces:**
- Consumes: `ULTWorldStateSubsystem::TravelToZone`, `IsTravelling` (Task 2); Kampf-Status wie in `ULTExplorationHUD::IsBattleActive` ermittelt
- Produces:
  - `UCLASS() class ALTZoneGate : public AActor` mit `UBoxComponent* Trigger` (Root, Overlap nur Pawn), `UPROPERTY(EditInstanceOnly, Category="Zone") TSoftObjectPtr<UWorld> TargetMap`, `UPROPERTY(EditInstanceOnly, Category="Zone") FName ArrivalTag`, `UPROPERTY(EditAnywhere, Category="Zone") float FadeSeconds = 0.5f`, `UPROPERTY(EditAnywhere, Category="Zone") float ArmDelaySeconds = 1.0f`
  - `namespace LTZoneGate { LOSTTOWER_API bool ShouldTravel(bool bIsPlayerPawn, bool bBattleActive, bool bTravelling, bool bArmed, bool bHasTarget); }` – nur true, wenn Spieler, kein Kampf, nicht schon unterwegs, scharf und Ziel gesetzt
  - Ablauf: Overlap → `ShouldTravel` → `PlayerCameraManager->StartCameraFade(0, 1, FadeSeconds, FLinearColor::Black, false, true)` → Timer `FadeSeconds` → `TravelToZone`. Eingabe des Helden während der Abblende sperren (`DisableInput`).

- [ ] **Step 1: Failing test** `LostTower.Zone.GateShouldTravel`: true nur für `(true,false,false,true,true)`; je ein Fall mit jedem einzelnen Flag umgedreht → false (5 Asserts).
- [ ] **Step 2:** Test laufen lassen → FAIL.
- [ ] **Step 3:** `ALTZoneGate` implementieren.
- [ ] **Step 4:** `Automation RunTests LostTower` → alle PASS.
- [ ] **Step 5: Commit** `feat: add zone gate with fade transition`

### Task 4: Zonennamen-Einblendung `ALTZoneInfo`

**Files:**
- Create: `Source/LostTower/Public/World/LTZoneInfo.h`, `Source/LostTower/Private/World/LTZoneInfo.cpp`
- Modify: `Source/LostTower/Public/UI/LTExplorationHUD.h`, `Source/LostTower/Private/UI/LTExplorationHUD.cpp`, `WBP_ExplorationHUD` (per Widget-Toolset)

**Interfaces:**
- Produces:
  - `UCLASS() class ALTZoneInfo : public AInfo` mit `UPROPERTY(EditInstanceOnly, Category="Zone") FText ZoneName` (später Träger für Ambience/Musik der Zone)
  - HUD: `UPROPERTY(meta=(BindWidgetOptional)) UWidget* ZoneNamePanel`, `UPROPERTY(meta=(BindWidgetOptional)) UTextBlock* ZoneNameText`; in `NativeConstruct` erstes `ALTZoneInfo` suchen, Text setzen, Panel 3,0 s sichtbar, dann `Collapsed`. Ohne `ALTZoneInfo` oder ohne Widgets: nichts tun.
  - `WBP_ExplorationHUD`: oben mittig `ZoneNamePanel` (Border, halbtransparent schwarz) mit `ZoneNameText` (Schriftgröße 36), Standard `Collapsed`.

- [ ] **Step 1:** Implementieren (kein Unit-Test: reine Anzeige; Verhalten wird in Task 9 im PIE geprüft).
- [ ] **Step 2:** Live Coding kompiliert ohne Fehler; `Automation RunTests LostTower` → alle PASS.
- [ ] **Step 3: Commit** `feat: show zone name on arrival`
- [ ] **Step 4: Full Build anfordern.** Nutzer bitten: Editor schließen, in Rider bauen, Editor öffnen, Fortsetzungsnachricht senden („Weiter mit M5a Task 4 Step 5: WBP_ExplorationHUD Widgets ergänzen, dann Task 5“).
- [ ] **Step 5:** Nach Neustart `ZoneNamePanel`/`ZoneNameText` in `WBP_ExplorationHUD` anlegen, kompilieren, speichern. Commit `feat: zone name widget in exploration HUD`.

### Task 5: `L_Bay` Graybox (Vorlage für alle Außen-Maps)

**Files:**
- Create: `/Game/LostTower/Maps/L_Bay`

**Interfaces:**
- Consumes: `ALTZoneGate`, `ALTZoneInfo`, `BP_Campfire`, `BP_Chest`, `BP_Inscription`, `BP_OverworldEnemy` + `TargetPoint`-Patrouillen, `ALTBattleArena`, `ALTBattleManager` (Eigenschaften wie in `L_Island` übernehmen)
- Produces: Standard-Ausstattung jeder Außen-Map (Tasks 6–7 übernehmen sie): Licht aus `L_Island` kopiert (Directional Light goldener Nachmittag, SkyAtmosphere, SkyLight, ExponentialHeightFog, PostProcessVolume unbound), `NavMeshBoundsVolume` über die ganze spielbare Fläche, Blocking Volumes rundum, `ALTZoneInfo`, Turm-Platzhalter (Zylinder ~8 m × 120 m in Fernrichtung), Outliner-Ordner `Lighting`, `Gameplay/Gates`, `Gameplay/Campfires`, `Gameplay/Chests`, `Gameplay/Inscriptions`, `Gameplay/Enemies`, `Blockout`

Layout `L_Bay`: Sandsichel ~120 × 60 m, links/rechts Klippen-Blöcke, vorne flaches Wasser (Ocean wie in `L_Island` oder Platzhalter-Ebene) + Blocking Volume, hinten Dschungelrand mit **einem** Tor. Wrack-Platzhalter (Blöcke) mit PlayerStart ohne Tag + Lagerfeuer 1. Eine Schleife (z. B. Felsvorsprung an der Klippe mit Truhe). Lagerfeuer 2 vor dem Tor. Arena als ebene Fläche ~20 × 20 m abseits des Pfads. Tor → `L_Jungle`, `ArrivalTag = FromBay`; PlayerStart `PlayerStartTag = FromJungle` 6 m vor dem Tor, außerhalb des Triggers, Blick in die Bucht. `ZoneName` = „Die Bucht“.

- [ ] **Step 1:** Map anlegen, Standard-Ausstattung + Layout per Python/MCP bauen, speichern.
- [ ] **Step 2:** NavMesh bauen; per NavMeshToolset prüfen, dass Pfad Wrack → Tor erreichbar ist.
- [ ] **Step 3:** PIE: von Start bis Tor laufen, 1 Kampf gewinnen, Truhe öffnen, rasten. Laufzeit Start → Tor ohne Kämpfe notieren.
- [ ] **Step 4: Commit** `feat: L_Bay graybox`

### Task 6: `L_Jungle` Graybox

**Files:** Create `/Game/LostTower/Maps/L_Jungle`

Layout: gewundener Hauptpfad ~350 m von Tor Bucht zu Tor Gebirge, 2 Schleifen (eine mit Elite, eine mit Truhe + Aussichtspunkt mit Turm-Blick), Ruinen-Platzhalter, Arena-Lichtung. Lagerfeuer in der Mitte und vor dem Gebirgstor. Tore: zurück → `L_Bay` (`FromJungle`), vor → `L_Mountain` (`FromJungle`). PlayerStarts `FromBay` (am Bucht-Tor) und `FromMountain` (am Gebirgstor). `ZoneName` = „Der Dschungel“.

- [ ] **Step 1:** Map nach Vorlage Task 5 bauen, speichern.
- [ ] **Step 2:** NavMesh bauen, Erreichbarkeit beider Tore prüfen.
- [ ] **Step 3:** PIE: Bucht → Dschungel → zurück in die Bucht → wieder Dschungel. Held behält Level/HP/Items; besiegter Gegner bleibt weg; Ankunft jeweils am passenden Tor.
- [ ] **Step 4: Commit** `feat: L_Jungle graybox`

### Task 7: `L_Mountain` Graybox

**Files:** Create `/Game/LostTower/Maps/L_Mountain`

Layout: Serpentinen-Bergpfad ~350 m mit Höhenunterschied ~60 m (Rampen max. 30°, kein Springen), 2 Schleifen (Elite, Truhe), Arena auf einem Plateau, oben Turmsockel-Platzhalter mit Tor → `L_TowerHall` (`ArrivalTag = FromMountain`), Lagerfeuer in der Mitte und davor. Tor zurück → `L_Jungle` (`FromMountain`). PlayerStart `FromJungle`. Licht wie Vorlage, zusätzlich dichterer Height Fog und kühlere Post-Process-Weißbalance. `ZoneName` = „Das Gebirge“.

- [ ] **Step 1:** Map bauen, speichern.
- [ ] **Step 2:** NavMesh bauen, Erreichbarkeit Turmtor prüfen (Rampen begehbar für Held und Gegner).
- [ ] **Step 3:** PIE: Dschungel → Gebirge → zurück → Gebirge.
- [ ] **Step 4: Commit** `feat: L_Mountain graybox`

### Task 8: `L_TowerHall` Graybox

**Files:** Create `/Game/LostTower/Maps/L_TowerHall`

Layout: Vorraum (PlayerStart `FromMountain`, Lagerfeuer, Inschrift, **kein** Rückweg-Tor; das Eingangstor ist ein geschlossener Block), Gang, Halle = Arena mit Golem-Boss (vorhandene Boss-Konfiguration aus M4a). Licht: dunkel, Fackel-Platzhalter als Point Lights, Lumen. `ZoneName` = „Die Turmhalle“.

- [ ] **Step 1:** Map bauen, speichern.
- [ ] **Step 2:** PIE: Gebirge → Turmhalle → rasten → Boss-Kampf starten.
- [ ] **Step 3: Commit** `feat: L_TowerHall graybox`

### Task 9: Gesamt-Durchlauf und Doku

**Files:**
- Modify: `Config/DefaultEngine.ini` (`GameDefaultMap` + `EditorStartupMap` von `L_Graybox` → `/Game/LostTower/Maps/L_Bay.L_Bay`), `Docs/GDD.md` (Zeitplan)

- [ ] **Step 1:** Startmaps setzen.
- [ ] **Step 2:** Kompletter PIE-Durchlauf Bucht → Boss mit allen Review-Focus-Fällen: Ankunft nie im Tor-Trigger; Tor während Kampf ohne Wirkung; Niederlage im Gebirge mit Save im Dschungel → Neustart im Dschungel mit gespeichertem Stand; Zonenname bei jeder Ankunft; `L_Island` ohne Einblendung, ohne Fehler.
- [ ] **Step 3:** Gemessene Laufzeiten pro Zone (mit Kämpfen) in `Docs/GDD.md` unter „Welt & Erkundung“ eintragen, Abweichung zu 9/9/9/3 Min. nennen.
- [ ] **Step 4:** `Automation RunTests LostTower` → alle PASS.
- [ ] **Step 5: Commit** `docs: zone graybox playthrough times`

## Folgepläne (nicht Teil von M5a)

- **M5b Gelände & Landscape-Material:** Landscape pro Außen-Map nach Graybox-Form, eigenes `M_Landscape_Island` (5 Layer + Pfad, Physical Materials), Water-Plugin in der Bucht.
- **M5c Dressing:** PCG-Graph mit Biom-Parameter, Megascans/Fab-Import (`Docs/Assets.md`), Ruinen-Kit, `BP_IslandBackdrop`, Wrack.
- **M5d Atmosphäre:** Licht-Feinschliff, Ambience/Musik pro Zone über `ALTZoneInfo`.
- Gegner-Assets und MetaHuman-Held: eigene Planung.
