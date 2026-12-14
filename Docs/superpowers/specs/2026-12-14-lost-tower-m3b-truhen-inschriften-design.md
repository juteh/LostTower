# M3b – Truhen, Inschriften, Interaktionshinweis (Design)

Stand: 14.12.2026 · freigegeben vom Nutzer („ja kannst anfangen“)

## Absicht

GDD „Interaktables“: Schatztruhen belohnen Erkundung, Inschriften erzählen über eine Textbox.
Dazu ein einheitlicher Interaktionshinweis im Erkundungs-HUD statt 3D-Text pro Objekt.

## Ziele

- **Truhe** (`ALTChest`): Beute pro Instanz (`TMap<FName,int32> Loot`, Item- oder Ausrüstungs-Ids).
  E öffnet: Deckel klappt auf, Beute ins Inventar, Textbox „Gefunden: Heiltrank ×2, Eisenschwert“.
  Einmalig. Geöffnete Truhen stehen im Speicherstand (`OpenedChests`); Neustart nach Niederlage
  setzt auf den Speicherstand zurück (Truhe wieder zu, Beute weg – wie das Inventar).
- **Inschrift** (`ALTInscription`): Seiten `TArray<FText>`. E öffnet die Textbox, E blättert, nach der
  letzten Seite schließt E. Solange die Textbox offen ist, bewegt sich der Held nicht.
- **Hinweis im HUD**: unten Mitte „E – Öffnen / Lesen / Rasten“ – Text liefert `GetInteractText()` des
  nächsten Objekts. Leerer Text = kein Hinweis (z. B. offene Truhe). Im Kampf und bei offener Textbox
  verborgen.
- **Lagerfeuer** verliert die 3D-Schrift (PromptText, Tick, FacingYaw); „Ausgeruht – gespeichert“ kommt
  über die Textbox.

## Nicht-Ziele

HP/MP im Erkundungs-HUD (eigener Schritt), Truhen-Glow (Niagara, M4), echte Meshes (Nutzer setzt
Fab-Assets später in die Blueprints), Dialogverzweigung.

## Ansätze

1. **Zentrales HUD + Textbox-Subsystem (gewählt).** Ein Welt-Subsystem hält die Seiten, ein
   Widget zeigt Hinweis und Textbox. Einheitlich, immer lesbar, lange Texte möglich.
2. 3D-Text pro Objekt (wie bisher am Lagerfeuer). Hübscher in der Welt, bei Inschriften unlesbar.
3. Pro Objekt ein eigenes Widget. Doppelte Logik, kein gemeinsamer Hinweis.

## Aufbau (Entscheidungen)

- `FLTTextPager` (reine Logik, testbar): Open(Pages), Advance() → true solange offen, Current(), HasMore().
- `ULTTextBoxSubsystem : UWorldSubsystem`: ShowPages(Pages, Hero), Advance(), IsOpen();
  Delegates OnPageChanged(Text, bHasMore), OnClosed. Öffnen/Schließen sperrt bzw. erlaubt
  Bewegungseingabe des Controllers (`SetIgnoreMoveInput`).
- `ULTInteractionLibrary::InteractNearest`: ist die Textbox offen → Advance; im Kampf → nichts;
  sonst nächstes Interactable. Neu `FindNearest(Hero)` für den Hinweis.
- `ULTExplorationHUD : UUserWidget` (C++-Basis, BindWidget: HintPanel, HintText, TextBoxPanel,
  TextBoxBody, MoreIndicator). `WBP_ExplorationHUD` erzeugt BP_Hero in BeginPlay.
- `ULTWorldStateSubsystem`: zweites Register `OpenedChests` (gleicher Typ wie besiegte Gegner),
  wird gespeichert/wiederhergestellt, Lagerfeuer setzt es **nicht** zurück.
- `LTChest::FormatLoot(Loot, ItemTable, EquipTable)` → Anzeigenamen aus DT_Items/DT_Equipment,
  unbekannte Id → Id selbst. Sortiert nach Id für stabile Ausgabe.
- Truhe: Id = Actor-FName (wie Lagerfeuer). Graybox: Kiste + Deckel an Scharnier-Szenekomponente,
  Deckel dreht in ~0,4 s auf (Tick nur während der Animation). Bereits geöffnet bei BeginPlay →
  Deckel sofort offen.
- Assets: `/Game/LostTower/World/BP_Chest`, `BP_Inscription`, `/Game/LostTower/UI/WBP_ExplorationHUD`.
  L_Graybox: 2 Truhen + 1 Inschrift als Testobjekte.

## Dem Umsetzer überlassen

Layout-Details des Widgets, Graybox-Maße, genaue Formulierungen.
