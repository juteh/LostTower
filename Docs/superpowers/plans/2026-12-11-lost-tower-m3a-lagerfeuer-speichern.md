# Lost Tower M3a – Lagerfeuer & Speichern Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Rasten am Lagerfeuer heilt, setzt Gegner zurück und speichert; Niederlage startet am letzten Lagerfeuer neu.

**Architecture:** Pure Funktionen in `LTSave` (Capture/Apply/Rest) mit Tests; `ULTSaveGame`; Speichern/Neustart/Wiederherstellen im `ULTWorldStateSubsystem`; `ALTCampfire` implementiert `ILTInteractable`; `ULTInteractionLibrary::InteractNearest` für BP_Hero.

**Tech Stack:** UE 5.9 C++, USaveGame, UINTERFACE, Enhanced Input, Automation Tests.

**Spec:** `Docs/superpowers/specs/2026-12-11-lost-tower-m3a-lagerfeuer-speichern-design.md`

## Global Constraints

- Alle neuen UCLASS/USTRUCT/UPROPERTY in Task 1 (ein Build).
- Tests: Namespace `LTTestM3a`, Namen `LostTower.Save.*`.
- Slot `LostTower`, User 0. Interaktionsradius 250. Taste E.
- Nur L_Graybox und `Content/LostTower/*` anfassen.

## Review Focus

1. Laden mit angelegter Ausrüstung → Werte = Basis(Level) + Bonus, kein doppelter Bonus (Test ApplyWithEquipment).
2. Gespeicherte HP > neues MaxHP (Datenänderung) → geklemmt (Test ApplyClamps).
3. Niederlage ohne Save → altes Verhalten (PIE).
4. Zwei Interactables in Reichweite → nächstes gewinnt (Code-Review; Truhen kommen später).
5. Gegner nach dem Speichern besiegt, dann Niederlage → Gegner wieder da (PIE).

---

### Task 1: C++ (Typen, Logik, Tests, Klassen)

**Files:** Create `Save/LTSave.h/.cpp` (FLTHeroSave, ULTSaveGame, namespace LTSave), `World/LTInteractable.h/.cpp` (ULTInteractable/ILTInteractable, ULTInteractionLibrary), `World/LTCampfire.h/.cpp`, `Tests/LTSaveTests.cpp`; Modify `AI/LTDefeatedRegistry.h/.cpp` (Save/Neustart), `Combat/LTBattleManager.cpp` (Niederlage → `RestartFromLastSave`).

**Interfaces (Produces):**
- `void LTSave::CaptureHero(const ULTCombatantComponent&, const ULTInventoryComponent&, const ULTEquipmentComponent*, FLTHeroSave& Out)`
- `void LTSave::ApplyHero(const FLTHeroSave&, ULTCombatantComponent&, ULTInventoryComponent&, ULTEquipmentComponent*, const UCurveTable& Growth)`
- `void LTSave::RestStats(FLTCombatStats&)`
- `TArray<FName> FLTDefeatedRegistry::ToArray() const`, `void FLTDefeatedRegistry::SetFrom(const TArray<FName>&)`
- Subsystem: `bool SaveAtCampfire(FName CampfireId, APawn* Hero)`, `bool HasSave() const`, `void RestartFromLastSave(const UObject* WorldContext)`.
- `ALTCampfire`: `RestAndSave(APawn*)`, Komponenten `InteractRange` (Sphere 250), `Mesh`, `FireLight`, `PromptText`, `RespawnPoint`.
- `ULTInteractionLibrary::InteractNearest(APawn* Hero) -> bool`.

- [ ] Tests schreiben: `LostTower.Save.CaptureApplyRoundtrip` (Level 3, EP 120, HP 20, MP 4, Items {Potion 2}, Equipped {Weapon BronzeSword} → nach Apply auf frische Komponenten gleiche Werte, ST = Basis(3)+5), `LostTower.Save.ApplyClamps` (HP 999 → MaxHP; MP -5 → 0; HP 0 → 1), `LostTower.Save.RestStats` (HP/MP voll), `LostTower.Save.RegistryArray` (SetFrom {A,B} → Contains; ToArray Num 2).
- [ ] Implementieren; Rider-Build (Live Coding); Konsole `Automation RunTests LostTower` → 56/56.

### Task 2: Assets & Verdrahtung

- `IA_Interact` (Bool) + IMC_Default E; BP_Hero: Started → `InteractNearest(self)`.
- `BP_Campfire` (Parent ALTCampfire, Zylinder 60×60×30, M_Graybox), in L_Graybox bei (-600, 600, 0).

### Task 3: PIE + Commit

- [ ] Held schwächen, Gegner besiegen, am Feuer E → HP/MP voll, Gegner zurück, Slot existiert.
- [ ] Danach Gegner besiegen, Niederlage erzwingen → Neustart am Feuer, Werte/Inventar wie gespeichert, besiegter Gegner wieder da.
- [ ] Suite grün, GDD-Zeile, Commit `feat: campfire rest and save`.
