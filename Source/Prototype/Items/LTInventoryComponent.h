#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LTInventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLTOnInventoryChanged);

/** Verbrauchsitems des Helden: Item-Id (Zeile in DT_Items) → Anzahl. */
UCLASS(ClassGroup = (LostTower), meta = (BlueprintSpawnableComponent))
class PROTOTYPE_API ULTInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULTInventoryComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	TMap<FName, int32> Items;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FLTOnInventoryChanged OnInventoryChanged;

	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetCount(FName Item) const;

	/** Count <= 0 wird ignoriert. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void AddItem(FName Item, int32 Count);

	/** false, wenn keins vorhanden ist. Einträge mit Anzahl 0 werden entfernt. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool ConsumeItem(FName Item);

	/** Alle Items mit Anzahl > 0, alphabetisch. */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	TArray<FName> GetItemIds() const;
};
