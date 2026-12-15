#include "Items/LTInventoryComponent.h"

ULTInventoryComponent::ULTInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

int32 ULTInventoryComponent::GetCount(FName Item) const
{
	const int32* Count = Items.Find(Item);
	return Count ? *Count : 0;
}

void ULTInventoryComponent::AddItem(FName Item, int32 Count)
{
	if (Count <= 0 || Item.IsNone())
	{
		return;
	}
	Items.FindOrAdd(Item) += Count;
	OnInventoryChanged.Broadcast();
}

bool ULTInventoryComponent::ConsumeItem(FName Item)
{
	int32* Count = Items.Find(Item);
	if (!Count || *Count <= 0)
	{
		return false;
	}
	if (--(*Count) <= 0)
	{
		Items.Remove(Item);
	}
	OnInventoryChanged.Broadcast();
	return true;
}

TArray<FName> ULTInventoryComponent::GetItemIds() const
{
	TArray<FName> Ids;
	for (const TPair<FName, int32>& Pair : Items)
	{
		if (Pair.Value > 0)
		{
			Ids.Add(Pair.Key);
		}
	}
	Ids.Sort(FNameLexicalLess());
	return Ids;
}
