# M3a – Lagerfeuer & Speichern – Design

Nutzer: „ok kannst fortsetzen“ (11.12.2026), Detailentscheidungen delegiert. Quelle: GDD „Interaktables → Lagerfeuer“, „Niederlage“.

## Ziel

Am Lagerfeuer drückt der Held **E**: HP/MP voll, besiegte Gegner kehren zurück, Spielstand wird gespeichert (SaveGame).
Bei einer Niederlage startet das Spiel am zuletzt benutzten Lagerfeuer mit dem dort gespeicherten Stand neu.

**Nicht-Ziele:** Hauptmenü/„Fortsetzen“ beim Spielstart, Speichern überall, Niagara-Feuer und MetaSound-Knistern (VFX/Audio-Block), Truhen.
**Anti-Ziele:** Speichern verliert Ausrüstung/Inventar/Level; Neustart nach Niederlage lässt Gegner fehlen, die nach dem Speichern besiegt wurden.

## Ansätze

1. **C++-Kern + kleine BP-Verdrahtung (gewählt):** `FLTHeroSave` + pure Capture/Apply (testbar), `ULTSaveGame`, Speichern/Neustart im
   `ULTWorldStateSubsystem`, `ALTCampfire` mit Interaktions-Interface. BP_Hero bekommt nur `IA_Interact` → `ULTInteractionLibrary::InteractNearest`.
2. Alles in Blueprint (SaveGame-BP, Interface-BP): nicht automatisiert testbar. Verworfen.

## Entscheidungen (Claude)

- `FLTHeroSave` (USTRUCT): Level, Experience, HP, MP, Items, Equipped. `ULTSaveGame`: Hero, MapName, CampfireId, DefeatedEnemies.
- Laden setzt Inventar und Ausrüstung, dann `ApplyLevelStats(Level)` + Ausrüstungsbonus, dann Experience, HP/MP (auf 1..Max bzw. 0..Max geklemmt).
- Slot `LostTower`, User 0.
- Rast: HP=MaxHP, MP=MaxMP, `ResetDefeatedEnemies`, speichern. Besiegt-Liste im Save ist danach leer (für späteres Überall-Speichern trotzdem mitgeführt).
- Niederlage: Save vorhanden → Besiegt-Liste aus dem Save, Level `MapName` öffnen, nach `OnWorldBeginPlay` Held wiederherstellen und an `RespawnPoint`
  des Lagerfeuers `CampfireId` setzen. Ohne Save: altes Verhalten (Level neu laden).
- `ILTInteractable` (BlueprintNativeEvent `Interact(APawn*)`, `GetInteractText()`), nächstes überlappendes Interactable gewinnt (Truhen später).
- Hinweis „E – Rasten“ als TextRender am Lagerfeuer, nur sichtbar, solange der Held im Radius (250) ist; nach dem Rasten 2 s „Ausgeruht – gespeichert“.
- Input `IA_Interact` (Bool) auf **E** in IMC_Default.
- Graybox: `BP_Campfire` (Zylinder, orange PointLight) in L_Graybox bei (-600, 600).
- Pausenmenü-„Speichern“ bleibt deaktiviert (Speichern nur am Lagerfeuer laut GDD).
