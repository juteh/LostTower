#include "Items/LTEquipmentComponent.h"
#include "Items/LTEquipment.h"
#include "Items/LTInventoryComponent.h"
#include "Combat/LTCombatantComponent.h"
#include "Engine/DataTable.h"

ULTEquipmentComponent::ULTEquipmentComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void ULTEquipmentComponent::BeginPlay()
{
	Super::BeginPlay();
	RefreshBonus();
}

bool ULTEquipmentComponent::Equip(FName Item)
{
	ULTInventoryComponent* Inventory = GetOwnerInventory();
	ULTCombatantComponent* Combatant = GetOwnerCombatant();
	return Inventory && Combatant && EquipWith(Item, *Inventory, *Combatant);
}

bool ULTEquipmentComponent::Unequip(ELTEquipSlot Slot)
{
	ULTInventoryComponent* Inventory = GetOwnerInventory();
	ULTCombatantComponent* Combatant = GetOwnerCombatant();
	return Inventory && Combatant && UnequipWith(Slot, *Inventory, *Combatant);
}

FName ULTEquipmentComponent::GetEquipped(ELTEquipSlot Slot) const
{
	const FName* Item = Equipped.Find(Slot);
	return Item ? *Item : NAME_None;
}

TArray<FName> ULTEquipmentComponent::GetOwnedForSlot(ELTEquipSlot Slot) const
{
	const ULTInventoryComponent* Inventory = GetOwnerInventory();
	return Inventory ? GetOwnedForSlotIn(Slot, *Inventory) : TArray<FName>();
}

FText ULTEquipmentComponent::GetEquipmentLabel(FName Item) const
{
	const FLTEquipmentRow* Row = FindRow(Item);
	if (!Row)
	{
		return FText::FromName(Item);
	}
	return FText::Format(NSLOCTEXT("LostTower", "EquipmentLabel", "{0} ({1})"),
		Row->DisplayName, FText::FromString(LTEquipment::FormatBonus(Row->ToBonus())));
}

void ULTEquipmentComponent::RefreshBonus()
{
	if (ULTCombatantComponent* Combatant = GetOwnerCombatant())
	{
		RefreshBonusOn(*Combatant);
	}
}

bool ULTEquipmentComponent::EquipWith(FName Item, ULTInventoryComponent& Inventory, ULTCombatantComponent& Combatant)
{
	const FLTEquipmentRow* Row = FindRow(Item);
	if (!Row || Inventory.GetCount(Item) <= 0)
	{
		return false;
	}
	const FName Old = GetEquipped(Row->Slot);
	Inventory.ConsumeItem(Item);
	if (!Old.IsNone())
	{
		Inventory.AddItem(Old, 1);
	}
	Equipped.Add(Row->Slot, Item);
	RefreshBonusOn(Combatant);
	OnEquipmentChanged.Broadcast();
	return true;
}

bool ULTEquipmentComponent::UnequipWith(ELTEquipSlot Slot, ULTInventoryComponent& Inventory, ULTCombatantComponent& Combatant)
{
	const FName Old = GetEquipped(Slot);
	if (Old.IsNone())
	{
		return false;
	}
	Equipped.Remove(Slot);
	Inventory.AddItem(Old, 1);
	RefreshBonusOn(Combatant);
	OnEquipmentChanged.Broadcast();
	return true;
}

TArray<FName> ULTEquipmentComponent::GetOwnedForSlotIn(ELTEquipSlot Slot, const ULTInventoryComponent& Inventory) const
{
	TArray<FName> Result;
	for (const FName& Id : Inventory.GetItemIds())
	{
		const FLTEquipmentRow* Row = FindRow(Id);
		if (Row && Row->Slot == Slot)
		{
			Result.Add(Id);
		}
	}
	return Result;
}

void ULTEquipmentComponent::RefreshBonusOn(ULTCombatantComponent& Combatant)
{
	const FLTStatBonus Sum = EquipmentTable ? LTEquipment::SumBonus(*EquipmentTable, Equipped) : FLTStatBonus();
	LTEquipment::AddBonus(Combatant.Stats, AppliedBonus, -1);
	LTEquipment::AddBonus(Combatant.Stats, Sum, 1);
	LTEquipment::ClampVitals(Combatant.Stats);
	AppliedBonus = Sum;
	Combatant.BroadcastStats();
}

void ULTEquipmentComponent::RemoveAppliedBonusFrom(ULTCombatantComponent& Combatant)
{
	LTEquipment::AddBonus(Combatant.Stats, AppliedBonus, -1);
	AppliedBonus = FLTStatBonus();
}

void ULTEquipmentComponent::ResetAppliedBonusOn(ULTCombatantComponent& Combatant)
{
	AppliedBonus = FLTStatBonus();
	RefreshBonusOn(Combatant);
}

const FLTEquipmentRow* ULTEquipmentComponent::FindRow(FName Item) const
{
	return EquipmentTable ? EquipmentTable->FindRow<FLTEquipmentRow>(Item, TEXT("FindEquipment"), false) : nullptr;
}

ULTInventoryComponent* ULTEquipmentComponent::GetOwnerInventory() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<ULTInventoryComponent>() : nullptr;
}

ULTCombatantComponent* ULTEquipmentComponent::GetOwnerCombatant() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<ULTCombatantComponent>() : nullptr;
}
