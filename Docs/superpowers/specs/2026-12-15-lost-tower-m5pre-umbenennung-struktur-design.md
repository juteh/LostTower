# M5-pre – Projekt-Umbenennung & Struktur (Design)

Datum: 15.12.2026 · Status: vom Nutzer freigegeben (Grilling am 15.12.2026)

## Absicht
Das Projekt heißt technisch noch „Prototype“ (uproject, Ordner, C++-Modul). Vor dem Weltbau in L_Island wird
es auf „LostTower“ umgestellt, eigener Content nach Feature sortiert und Fremdinhalt so behandelt, dass das
Git-LFS-Kontingent (GitHub frei: 1 GB Speicher) nicht überläuft.

## Entscheidungen
1. **Umbenennung vollständig (Q1 c):** C++-Modul `Prototype` → `LostTower`, `PROTOTYPE_API` → `LOSTTOWER_API`,
   Targets `LostTower`/`LostTowerEditor`, `LostTower.uproject`, Ordner `…/Abschlussprojekt/LostTower`.
   Blueprints finden ihre Klassen über `+PackageRedirects=(OldName="/Script/Prototype",NewName="/Script/LostTower")`.
2. **Fremdinhalt – Staging (Q16–Q19, ersetzt Q8/Q13):** Alle Importe liegen in `/Game/_Staging/Imports/<Paket>`,
   `Content/_Staging/` ist in `.gitignore`. Fab installiert in eigene Ordner → nach jeder Installation im Editor nach
   `_Staging/Imports` verschieben. Vorhandene Fremdordner (`Fab`, `Megascans`, `MSPresets`, `MWLandscapeAutoMaterial`,
   `AutoLandscape`) ziehen jetzt einmalig dorthin. **Übernehmen** = im Editor samt Abhängigkeiten in den
   Feature-Ordner unter `/Game/LostTower` verschieben + Credits-Eintrag in `Docs/Assets.md`.
   Ausnahme bewusst akzeptiert (Q18 a): L_Island referenziert das MW-Auto-Material im Staging – in einem frischen Klon
   fehlt es, bis es übernommen wird. Kleine, schon genutzte Fremd-Assets werden sofort übernommen.
   Historie wird nicht umgeschrieben (Q14).
3. **Content nach Feature (Q9):** komplette Struktur unter `/Game/LostTower` (siehe Plan Task 3).
   `Effects` und `Fog` sind Eigenbau → `LostTower/VFX/{Campfire,Fog}`.
4. **Template-Reste (Q5):** Liste unbenutzter Assets, Nutzer löscht; Mannequins bleiben bis MetaHuman.
5. **C++ (Q6/Q11):** Public/Private-Split pro Domäne; Tests nach `Private/Tests`, umschlossen von
   `#if WITH_DEV_AUTOMATION_TESTS`.
6. **Reihenfolge (Q10):** Fab ausdünnen + Nutzer-Commit → Content-Umzug → C++/Umbenennung (ein Full Build durch
   Nutzer) → Memory-Umzug → Code-Review als Liste (Q7, Nutzer entscheidet).

## Nicht-Ziele
- Kein Verschieben von Fremdinhalt, kein Umschreiben der Git-Historie, kein eigenes Test-Modul.
- Kein Umbau auf Verdacht – Refactoring nur nach Review-Liste und Freigabe.

## Anti-Ziele
- Keine kaputten Referenzen: nach jedem Schritt lädt L_Graybox und L_Island ohne Warnungen, alle Tests grün.
- Claude löscht keine Dateien (außer `.superpowers/sdd`), pusht nicht, legt keine Branches an.
