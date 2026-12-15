#include "Combat/LTItems.h"

namespace LTItems
{
	int32 Apply(FLTCombatStats& Stats, const FLTItemRow& Item)
	{
		switch (Item.Effect)
		{
		case ELTItemEffect::RestoreHP:
		{
			if (Stats.HP <= 0)
			{
				return 0;
			}
			const int32 Restored = FMath::Clamp(Item.Amount, 0, Stats.MaxHP - Stats.HP);
			Stats.HP += Restored;
			return Restored;
		}
		case ELTItemEffect::RestoreMP:
		{
			if (Stats.HP <= 0)
			{
				return 0;
			}
			const int32 Restored = FMath::Clamp(Item.Amount, 0, Stats.MaxMP - Stats.MP);
			Stats.MP += Restored;
			return Restored;
		}
		case ELTItemEffect::Revive:
		{
			if (Stats.HP > 0)
			{
				return 0;
			}
			Stats.HP = FMath::Max(1, FMath::RoundToInt(Stats.MaxHP * Item.Amount / 100.0f));
			return Stats.HP;
		}
		default:
			return 0;
		}
	}
}
