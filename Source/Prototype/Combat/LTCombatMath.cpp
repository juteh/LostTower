#include "Combat/LTCombatMath.h"

namespace LTCombatMath
{
	namespace
	{
		bool AllDown(const TArray<FLTCombatStats>& Group)
		{
			for (const FLTCombatStats& Stats : Group)
			{
				if (Stats.HP > 0)
				{
					return false;
				}
			}
			return true;
		}
	}

	int32 PhysicalDamage(int32 Strength, int32 Defense, bool bTargetDefending, float Variance)
	{
		const int32 Base = Strength * 2 - Defense;
		int32 Damage = FMath::RoundToInt(Base * Variance);
		if (bTargetDefending)
		{
			Damage = FMath::RoundToInt(Damage * 0.5f);
		}
		return FMath::Max(Damage, 1);
	}

	float RollVariance(FRandomStream& Stream)
	{
		return Stream.FRandRange(0.9f, 1.1f);
	}

	ELTBattleOutcome EvaluateOutcome(const TArray<FLTCombatStats>& Heroes, const TArray<FLTCombatStats>& Enemies)
	{
		if (AllDown(Heroes))
		{
			return ELTBattleOutcome::Defeat;
		}
		if (AllDown(Enemies))
		{
			return ELTBattleOutcome::Victory;
		}
		return ELTBattleOutcome::Ongoing;
	}
}
