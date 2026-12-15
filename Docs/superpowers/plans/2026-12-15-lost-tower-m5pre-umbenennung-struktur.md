# M5-pre Umbenennung & Struktur Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Projekt technisch von „Prototype“ auf „LostTower“ umstellen, Content nach Feature sortieren, Fremdinhalt LFS-schonend behandeln.

**Spec:** `Docs/superpowers/specs/2026-12-15-lost-tower-m5pre-umbenennung-struktur-design.md`

## Global Constraints
- Claude löscht keine Dateien → Löschlisten an den Nutzer. Claude committet selbst pro Block, pusht nie.
- Assets nur im Editor verschieben (Referenzen werden mitgezogen), danach Fix Up Redirectors.
- Modulumbau = ein Full Build durch den Nutzer (Editor zu). Kein Live Coding.

### Task 1+2: Staging für Fremdinhalt
- [x] Abhängigkeitsanalyse L_Island/L_Graybox (Ergebnis: MW-Auto-Material ~415 MB genutzt → Staging statt Ausdünnen).
- [x] Fremd-Assets ermitteln, die L_Graybox/LostTower-Content/Effects/Fog schon nutzen (außer MW-Auto-Material) → in Feature-Ordner übernehmen.
- [x] `Fab`, `Megascans`, `MSPresets`, `MWLandscapeAutoMaterial`, `AutoLandscape` → `/Game/_Staging/Imports/<Paket>` (Editor, Fix Up Redirectors).
- [x] `.gitignore`: `Content/_Staging/`. Bisher getrackte Dateien der alten Fremdordner werden als gelöscht committet.
- [x] L_Island lädt mit Material; Commit `chore: staging folder for external imports` (inkl. L_Island-Stand, Docs/Assets.md).

### Task 3: Content-Umzug
Ziel unter `/Game/LostTower/`:
- `Core/` GameMode · `Core/Input/` IA_* · `Core/Materials/` M_Graybox
- `Characters/Hero/` BP_Hero · `Characters/Enemies/` BP_OverworldEnemy, BP_BattleEnemy, MI_GrayboxEnemy · `Characters/Enemies/AI/` BT_, BB_, BP_OverworldAIController
- `Combat/Data/` DT_Enemies, DT_Techniques, CT_HeroGrowth (+CSV) · `Items/Data/` DT_Items, DT_Equipment (+CSV)
- `World/Interactables/` BP_Campfire, BP_Chest, BP_Inscription · `World/Landscape/` MI_Landscape_Island
- `VFX/Campfire/` ← `/Game/Effects` · `VFX/Fog/` ← `/Game/Fog`
- `UI/HUD/` WBP_ExplorationHUD, WBP_BattleHUD, WBP_DamageNumber · `UI/Menus/` WBP_PauseMenu, WBP_MenuEntry, WBP_ChoiceButton, WBP_TargetButton
- `Maps/` L_Graybox, L_Island
- [x] Hart kodierte Asset-Pfade in C++ (`ConstructorHelpers`, `TEXT("/Game/...")`) und Config suchen und mitziehen.
- [x] Verschieben (Python `EditorAssetLibrary.rename_asset`), Fix Up Redirectors, `DefaultEngine.ini` Map-Pfade.
- [x] Prüfen: beide Maps laden, PIE-Kurztest in L_Graybox (Kampf, Truhe, Lagerfeuer), CSV-Reimport-Pfade.
  - Ruling: L_Island-Umzug brach die Landscape-Nanite-Referenz (privates Objekt im alten Paket) → Nanite aus, speichern, Map neu laden, Nanite an, speichern. Bei künftigen Map-Umzügen mit Landscape genauso vorgehen.
  - Ruling: DT_Enemies hatte CT_HeroGrowth.csv als Quelle → als `Combat/Data/DT_Enemies.csv` exportiert und als Quelle gesetzt.
- [x] Liste unbenutzter Template-Reste (`ThirdPerson`, `LevelPrototyping`) → Nutzer löscht. CSV-Quellen auf Platte mitverschieben.
- [x] Commit `refactor: feature-based content structure`.

### Task 4: C++-Modul LostTower + Public/Private
- [x] `Source/Prototype` → `Source/LostTower`, Domänen je `Public/<Domäne>` (Header) und `Private/<Domäne>` (cpp), Tests → `Private/Tests`.
- [x] `LostTower.Build.cs`, `LostTower.Target.cs`, `LostTowerEditor.Target.cs`, Modul-cpp, `PROTOTYPE_API` → `LOSTTOWER_API`, Epic-Copyright-Header entfernen.
- [x] Includes an neue Pfade anpassen (`PublicIncludePaths` auf `Public`, Includes bleiben `"Combat/..."`).
- [x] Tests mit `#if (waren schon abgesichert) WITH_DEV_AUTOMATION_TESTS` umschließen.
- [x] `DefaultEngine.ini`: `+PackageRedirects` für `/Script/Prototype`, GameName-Redirects auf `/Script/LostTower`. uproject-Modulname.
- [x] Nutzer: Editor zu, `Prototype.uproject` → `LostTower.uproject`, Ordner → `LostTower`, alte sln/Binaries/Intermediate löschen, Projektdateien generieren, Rider-Build, Editor öffnen.
- [x] Prüfen: Blueprints kompilieren, alle Tests `LostTower.*` grün, PIE-Kurztest.
  - Ergebnis: 27 Assets unter `/Game/LostTower` laden/kompilieren, alle C++-Eltern und RowStructs auf `/Script/LostTower`; 67/67 Tests grün; PIE L_Graybox: Kampf (Sieg), Truhe, Lagerfeuer (Save-Slot `LostTower`) ok.
  - Befund (vorher schon da, nicht durch Umbenennung): `WBP_BattleHUD` warnt „Input pin Manager … no longer exists on node Create Widget“.
  - Befund: `BP_Hero` erbt von `/Game/ThirdPerson/.../BP_ThirdPersonCharacter`, `BP_LostTowerGameMode` von `BP_ThirdPersonGameMode` → `ThirdPerson` ist **nicht** ungenutzt.
- [ ] Commit `refactor: rename module to LostTower with public/private split`.

### Task 5: Memory-Umzug
- [x] Memory-Dateien in den neuen Projektpfad-Ordner kopieren; Pfade darin aktualisieren.

### Task 6: Code-Review
- [ ] Review des gesamten `Source/LostTower`, Funde als Liste an Nutzer; nur Freigegebenes umsetzen.
