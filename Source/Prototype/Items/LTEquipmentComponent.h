#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/LTCombatTypes.h"
#include "LTEquipmentComponent.generated.h"

class UDataTable;
class ULTInventoryComponent;
class ULTCombatantComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLTOnEquipmentChanged);

/**
 * Ausrüstung des Helden: Slot → Teil-Id (Zeile in DT_Equipment).
 * Nicht angelegte Teile liegen im Inventar. Der angewendete Bonus wird mitgeführt,
 * damit er nach einem Neusetzen der Basiswerte (Level-Up) korrekt neu aufgeschlagen wird.
 */
UCLASS(ClassGroup = (LostTower), meta = (BlueprintSpawnableComponent))
class PROTOTYPE_API ULTEquipmentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULTEquipmentComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
	TObjectPtr<UDataTable> EquipmentTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Equipment")
	TMap<ELTEquipSlot, FName> Equipped;

	/** Bonus, der aktuell in den Werten des Combatants steckt. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Equipment")
	FLTStatBonus AppliedBonus;

	UPROPERTY(BlueprintAssignable, Category = "Equipment")
	FLTOnEquipmentChanged OnEquipmentChanged;

	/** Legt ein Teil aus dem Inventar an; ein altes Teil im Slot wandert zurück ins Inventar. */
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool Equip(FName Item);

	/** Legt das Teil im Slot ab (zurück ins Inventar). false bei leerem Slot. */
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool Unequip(ELTEquipSlot Slot);

	/** NAME_None bei leerem Slot. */
	UFUNCTION(BlueprintPure, Category = "Equipment")
	FName GetEquipped(ELTEquipSlot Slot) const;

	/** Teile im Inventar, die in diesen Slot passen (alphabetisch). */
	UFUNCTION(BlueprintPure, Category = "Equipment")
	TArray<FName> GetOwnedForSlot(ELTEquipSlot Slot) const;

	/** "{Name} ({Bonus})". */
	UFUNCTION(BlueprintPure, Category = "Equipment")
	FText GetEquipmentLabel(FName Item) const;

	/** Bonus neu berechnen und auf die Werte des Owner-Combatants aufschlagen. */
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	void RefreshBonus();

	// Owner-unabhängige Varianten (Tests, Battle Manager, Combatant).
	bool EquipWith(FName Item, ULTInventoryComponent& Inventory, ULTCombatantComponent& Combatant);
	bool UnequipWith(ELTEquipSlot Slot, ULTInventoryComponent& Inventory, ULTCombatantComponent& Combatant);
	TArray<FName> GetOwnedForSlotIn(ELTEquipSlot Slot, const ULTInventoryComponent& Inventory) const;
	void RefreshBonusOn(ULTCombatantComponent& Combatant);
	/** Zieht den angewendeten Bonus ab (ohne Klemmen) und setzt ihn auf 0 – vor einem Level-Up. */
	void RemoveAppliedBonusFrom(ULTCombatantComponent& Combatant);
	/** Basiswerte wurden neu gesetzt: Bonus gilt als nicht angewendet, dann neu aufschlagen. */
	void ResetAppliedBonusOn(ULTCombatantComponent& Combatant);

protected:
	virtual void BeginPlay() override;

private:
	const FLTEquipmentRow* FindRow(FName Item) const;
	ULTInventoryComponent* GetOwnerInventory() const;
	ULTCombatantComponent* GetOwnerCombatant() const;
};
