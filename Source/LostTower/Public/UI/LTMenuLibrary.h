#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Combat/LTCombatTypes.h"
#include "LTMenuLibrary.generated.h"

class UDataTable;
class UTexture2D;
class ULTInventoryComponent;
class ULTCombatantComponent;

/** Texte und Aktionen für das Pausenmenü (außerhalb des Kampfs). */
UCLASS()
class LOSTTOWER_API ULTMenuLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Mehrzeilig: Level, EP, HP, MP, Stärke, Magie, Verteidigung, Geschwindigkeit. */
	UFUNCTION(BlueprintPure, Category = "LostTower|Menu")
	static FText FormatStatus(const FLTCombatStats& Stats);

	/** Waffe, Schild, Helm, Rüstung, Accessoire. */
	UFUNCTION(BlueprintPure, Category = "LostTower|Menu")
	static FText GetSlotLabel(ELTEquipSlot Slot);

	/** Alle Slots in Enum-Reihenfolge. */
	UFUNCTION(BlueprintPure, Category = "LostTower|Menu")
	static TArray<ELTEquipSlot> GetAllSlots();

	/** "{Name} ({MP} MP)" je Zeile in Freischalt-Reihenfolge, leer → "Noch keine Techniken". */
	UFUNCTION(BlueprintPure, Category = "LostTower|Menu")
	static FText FormatKnownTechniques(const UDataTable* Techniques, int32 Level);

	/** Inventar-Ids, die in der Item-Tabelle stehen (alphabetisch). */
	UFUNCTION(BlueprintPure, Category = "LostTower|Menu")
	static TArray<FName> GetConsumableIds(const UDataTable* Items, const ULTInventoryComponent* Inventory);

	/** "{Name} x{Anzahl}". */
	UFUNCTION(BlueprintPure, Category = "LostTower|Menu")
	static FText GetItemLabel(const UDataTable* Items, FName Item, const ULTInventoryComponent* Inventory);

	/** Vorhanden und hätte Wirkung auf das Ziel. */
	UFUNCTION(BlueprintPure, Category = "LostTower|Menu")
	static bool CanUseItemOn(const UDataTable* Items, FName Item, const ULTInventoryComponent* Inventory, const ULTCombatantComponent* Target);

	/** Icon einer Zeile aus DT_Items, DT_Equipment oder DT_Techniques; nullptr ohne Icon, ohne Zeile oder bei fremder Tabelle. */
	UFUNCTION(BlueprintPure, Category = "LostTower|Menu")
	static UTexture2D* GetIcon(const UDataTable* Table, FName Row);

	/** Verbraucht und wendet an, nur wenn CanUseItemOn. */
	UFUNCTION(BlueprintCallable, Category = "LostTower|Menu")
	static bool UseItemOn(const UDataTable* Items, FName Item, ULTInventoryComponent* Inventory, ULTCombatantComponent* Target);
};
