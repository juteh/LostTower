#include "UI/LTMenuLibrary.h"
#include "Combat/LTCombatantComponent.h"
#include "Combat/LTItems.h"
#include "Combat/LTTechniques.h"
#include "Items/LTInventoryComponent.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"

namespace
{
	const FLTItemRow* FindItemRow(const UDataTable* Items, FName Item)
	{
		return Items ? Items->FindRow<FLTItemRow>(Item, TEXT("MenuItem"), false) : nullptr;
	}
}

FText ULTMenuLibrary::FormatStatus(const FLTCombatStats& Stats)
{
	FFormatNamedArguments Args;
	Args.Add(TEXT("Level"), Stats.Level);
	Args.Add(TEXT("EP"), Stats.Experience);
	Args.Add(TEXT("HP"), Stats.HP);
	Args.Add(TEXT("MaxHP"), Stats.MaxHP);
	Args.Add(TEXT("MP"), Stats.MP);
	Args.Add(TEXT("MaxMP"), Stats.MaxMP);
	Args.Add(TEXT("Strength"), Stats.Strength);
	Args.Add(TEXT("Magic"), Stats.Magic);
	Args.Add(TEXT("Defense"), Stats.Defense);
	Args.Add(TEXT("Speed"), Stats.Speed);
	return FText::Format(NSLOCTEXT("LostTower", "StatusSheet",
		"Level {Level}\nEP {EP}\nHP {HP}/{MaxHP}\nMP {MP}/{MaxMP}\nStärke {Strength}\nMagie {Magic}\nVerteidigung {Defense}\nGeschwindigkeit {Speed}"),
		Args);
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
	TArray<FText> Lines;
	if (Techniques)
	{
		for (const FName& Id : LTTechniques::Available(*Techniques, Level))
		{
			if (const FLTTechniqueRow* Row = Techniques->FindRow<FLTTechniqueRow>(Id, TEXT("MenuTechnique"), false))
			{
				Lines.Add(FText::Format(NSLOCTEXT("LostTower", "TechniqueLabel", "{0} ({1} MP)"), Row->DisplayName, FText::AsNumber(Row->MPCost)));
			}
		}
	}
	if (Lines.Num() == 0)
	{
		return NSLOCTEXT("LostTower", "NoTechniques", "Noch keine Techniken");
	}
	return FText::Join(FText::FromString(TEXT("\n")), Lines);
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

UTexture2D* ULTMenuLibrary::GetIcon(const UDataTable* Table, FName Row)
{
	const UScriptStruct* RowStruct = Table ? Table->GetRowStruct() : nullptr;
	if (!RowStruct)
	{
		return nullptr;
	}
	const TSoftObjectPtr<UTexture2D>* Icon = nullptr;
	if (RowStruct->IsChildOf(FLTItemRow::StaticStruct()))
	{
		const FLTItemRow* Found = Table->FindRow<FLTItemRow>(Row, TEXT("MenuIcon"), false);
		Icon = Found ? &Found->Icon : nullptr;
	}
	else if (RowStruct->IsChildOf(FLTEquipmentRow::StaticStruct()))
	{
		const FLTEquipmentRow* Found = Table->FindRow<FLTEquipmentRow>(Row, TEXT("MenuIcon"), false);
		Icon = Found ? &Found->Icon : nullptr;
	}
	else if (RowStruct->IsChildOf(FLTTechniqueRow::StaticStruct()))
	{
		const FLTTechniqueRow* Found = Table->FindRow<FLTTechniqueRow>(Row, TEXT("MenuIcon"), false);
		Icon = Found ? &Found->Icon : nullptr;
	}
	return Icon && !Icon->IsNull() ? Icon->LoadSynchronous() : nullptr;
}
