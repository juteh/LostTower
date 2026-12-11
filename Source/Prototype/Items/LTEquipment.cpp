#include "Items/LTEquipment.h"
#include "Engine/DataTable.h"

namespace LTEquipment
{
	FLTStatBonus SumBonus(const UDataTable& Table, const TMap<ELTEquipSlot, FName>& Equipped)
	{
		FLTStatBonus Sum;
		for (const TPair<ELTEquipSlot, FName>& Pair : Equipped)
		{
			const FLTEquipmentRow* Row = Table.FindRow<FLTEquipmentRow>(Pair.Value, TEXT("SumBonus"), false);
			if (!Row)
			{
				continue;
			}
			Sum.Strength += Row->Strength;
			Sum.Magic += Row->Magic;
			Sum.Defense += Row->Defense;
			Sum.Speed += Row->Speed;
			Sum.MaxHP += Row->MaxHP;
			Sum.MaxMP += Row->MaxMP;
		}
		return Sum;
	}

	void AddBonus(FLTCombatStats& Stats, const FLTStatBonus& Bonus, int32 Sign)
	{
		Stats.Strength += Sign * Bonus.Strength;
		Stats.Magic += Sign * Bonus.Magic;
		Stats.Defense += Sign * Bonus.Defense;
		Stats.Speed += Sign * Bonus.Speed;
		Stats.MaxHP += Sign * Bonus.MaxHP;
		Stats.MaxMP += Sign * Bonus.MaxMP;
	}

	void ClampVitals(FLTCombatStats& Stats)
	{
		Stats.HP = FMath::Min(Stats.HP, Stats.MaxHP);
		Stats.MP = FMath::Clamp(Stats.MP, 0, Stats.MaxMP);
	}

	FString FormatBonus(const FLTStatBonus& Bonus)
	{
		TArray<FString> Parts;
		auto Add = [&Parts](const TCHAR* Label, int32 Value)
		{
			if (Value != 0)
			{
				Parts.Add(FString::Printf(TEXT("%s %s%d"), Label, Value > 0 ? TEXT("+") : TEXT(""), Value));
			}
		};
		Add(TEXT("ST"), Bonus.Strength);
		Add(TEXT("MA"), Bonus.Magic);
		Add(TEXT("VE"), Bonus.Defense);
		Add(TEXT("GE"), Bonus.Speed);
		Add(TEXT("HP"), Bonus.MaxHP);
		Add(TEXT("MP"), Bonus.MaxMP);
		return Parts.Num() > 0 ? FString::Join(Parts, TEXT(", ")) : FString(TEXT("keine Boni"));
	}
}
