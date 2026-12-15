#include "UI/LTMenuLibrary.h"
#include "Combat/LTCombatantComponent.h"
#include "Combat/LTItems.h"
#include "Combat/LTTechniques.h"
#include "Items/LTInventoryComponent.h"
#include "Engine/DataTable.h"

namespace
{
	const FLTItemRow* FindItemRow(const UDataTable* Items, FName Item)
	{
		return Items ? Items->FindRow<FLTItemRow>(Item, TEXT("MenuItem"), false) : nullptr;
	}
}

FText ULTMenuLibrary::FormatStatus(const FLTCombatStats& Stats)
{
	return FText::FromString(FString::Printf(
		TEXT("Level %d\nEP %d\nHP %d/%d\nMP %d/%d\nStärke %d\nMagie %d\nVerteidigung %d\nGeschwindigkeit %d"),
		Stats.Level, Stats.Experience, Stats.HP, Stats.MaxHP, Stats.MP, Stats.MaxMP,
		Stats.Strength, Stats.Magic, Stats.Defense, Stats.Speed));
}

FText ULTMenuLibrary::GetSlotLabel(ELTEquipSlot Slot)
{
	switch (Slot)
	{
	case ELTEquipSlot::Weapon:    return NSLOCTEXT("LostTower", "SlotWeapon", "Waffe");
	case ELTEquipSlot::Shield:    return NSLOCTEXT("LostTower", "SlotShield", "Schild");
	case ELTEquipSlot::Helmet:    return NSLOCTEXT("LostTower", "SlotHelmet", "Helm");
	case ELTEquipSlot::Armor:     return NSLOCTEXT("LostTower", "SlotArmor", "Rüstung");
	case ELTEquipSlot::Accessory: return NSLOCTEXT("LostTower", "SlotAccessory", "Accessoire");
	default:                      return FText::GetEmpty();
	}
}

TArray<ELTEquipSlot> ULTMenuLibrary::GetAllSlots()
{
	return { ELTEquipSlot::Weapon, ELTEquipSlot::Shield, ELTEquipSlot::Helmet, ELTEquipSlot::Armor, ELTEquipSlot::Accessory };
}

FText ULTMenuLibrary::FormatKnownTechniques(const UDataTable* Techniques, int32 Level)
{
	TArray<FString> Lines;
	if (Techniques)
	{
		for (const FName& Id : LTTechniques::Available(*Techniques, Level))
		{
			if (const FLTTechniqueRow* Row = Techniques->FindRow<FLTTechniqueRow>(Id, TEXT("MenuTechnique"), false))
			{
				Lines.Add(FString::Printf(TEXT("%s (%d MP)"), *Row->DisplayName.ToString(), Row->MPCost));
			}
		}
	}
	if (Lines.Num() == 0)
	{
		return NSLOCTEXT("LostTower", "NoTechniques", "Noch keine Techniken");
	}
	return FText::FromString(FString::Join(Lines, TEXT("\n")));
}

TArray<FName> ULTMenuLibrary::GetConsumableIds(const UDataTable* Items, const ULTInventoryComponent* Inventory)
{
	TArray<FName> Result;
	if (Inventory)
	{
		for (const FName& Id : Inventory->GetItemIds())
		{
			if (FindItemRow(Items, Id))
			{
				Result.Add(Id);
			}
		}
	}
	return Result;
}

FText ULTMenuLibrary::GetItemLabel(const UDataTable* Items, FName Item, const ULTInventoryComponent* Inventory)
{
	const FLTItemRow* Row = FindItemRow(Items, Item);
	const FText Name = Row ? Row->DisplayName : FText::FromName(Item);
	return FText::Format(NSLOCTEXT("LostTower", "ItemLabel", "{0} x{1}"), Name, FText::AsNumber(Inventory ? Inventory->GetCount(Item) : 0));
}

bool ULTMenuLibrary::CanUseItemOn(const UDataTable* Items, FName Item, const ULTInventoryComponent* Inventory, const ULTCombatantComponent* Target)
{
	const FLTItemRow* Row = FindItemRow(Items, Item);
	if (!Row || !Inventory || !Target || Inventory->GetCount(Item) <= 0)
	{
		return false;
	}
	FLTCombatStats Preview = Target->Stats;
	return LTItems::Apply(Preview, *Row) > 0;
}

bool ULTMenuLibrary::UseItemOn(const UDataTable* Items, FName Item, ULTInventoryComponent* Inventory, ULTCombatantComponent* Target)
{
	if (!CanUseItemOn(Items, Item, Inventory, Target))
	{
		return false;
	}
	Inventory->ConsumeItem(Item);
	LTItems::Apply(Target->Stats, *FindItemRow(Items, Item));
	Target->BroadcastStats();
	return true;
}
