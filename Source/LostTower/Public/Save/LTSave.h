#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Combat/LTCombatTypes.h"
#include "LTSave.generated.h"

class UCurveTable;
class ULTCombatantComponent;
class ULTEquipmentComponent;
class ULTInventoryComponent;

/** Gespeicherter Zustand des Helden. Abgeleitete Werte (MaxHP, Stärke …) werden beim Laden aus Level + Ausrüstung neu berechnet. */
USTRUCT(BlueprintType)
struct LOSTTOWER_API FLTHeroSave
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Save")
	int32 Level = 1;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Save")
	int32 Experience = 0;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Save")
	int32 HP = 1;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Save")
	int32 MP = 0;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Save")
	TMap<FName, int32> Items;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Save")
	TMap<ELTEquipSlot, FName> Equipped;
};

/** Spielstand (Slot "LostTower"), geschrieben beim Rasten am Lagerfeuer. */
UCLASS()
class LOSTTOWER_API ULTSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Save")
	FLTHeroSave Hero;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Save")
	FName MapName;

	/** Actor-Name des Lagerfeuers im Level (siehe FLTIdSet zur Stabilität dieser Ids). */
	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Save")
	FName CampfireId;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Save")
	TArray<FName> DefeatedEnemies;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Save")
	TArray<FName> OpenedChests;
};

/** Speichern/Laden des Heldenzustands und Rasten. */
namespace LTSave
{
	inline const TCHAR* SlotName = TEXT("LostTower");
	constexpr int32 UserIndex = 0;

	LOSTTOWER_API void CaptureHero(const ULTCombatantComponent& Combatant, const ULTInventoryComponent& Inventory,
		const ULTEquipmentComponent* Equipment, FLTHeroSave& Out);

	/** Inventar und Ausrüstung setzen, Werte für Level neu berechnen (+ Ausrüstungsbonus), dann EP, HP (1..Max) und MP (0..Max). */
	LOSTTOWER_API void ApplyHero(const FLTHeroSave& Save, ULTCombatantComponent& Combatant, ULTInventoryComponent& Inventory,
		ULTEquipmentComponent* Equipment, const UCurveTable& Growth);

	/** HP und MP auf Maximum. */
	LOSTTOWER_API void RestStats(FLTCombatStats& Stats);
}
