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

	float ElementMultiplier(ELTElement Attack, ELTElement Weakness, ELTElement Resistance)
	{
		if (Attack == ELTElement::None)
		{
			return 1.0f;
		}
		if (Attack == Weakness)
		{
			return 2.0f;
		}
		if (Attack == Resistance)
		{
			return 0.5f;
		}
		return 1.0f;
	}

	int32 TechniqueDamage(int32 AttackStat, int32 Defense, float Power, float ElementMult, bool bTargetDefending, float Variance)
	{
		const int32 Base = FMath::RoundToInt(AttackStat * 2 * Power) - Defense;
		int32 Damage = FMath::RoundToInt(Base * Variance * ElementMult);
		if (bTargetDefending)
		{
			Damage = FMath::RoundToInt(Damage * 0.5f);
		}
		return FMath::Max(Damage, 1);
	}

	float FleeChance(int32 HeroSpeed, int32 FastestEnemySpeed)
	{
		return FMath::Clamp(0.5f + 0.05f * (HeroSpeed - FastestEnemySpeed), 0.2f, 0.95f);
	}

	ELTEnemyAction ChooseEnemyAction(float SpecialChance, float Roll)
	{
		return Roll < SpecialChance ? ELTEnemyAction::Charge : ELTEnemyAction::Attack;
	}

	int32 ChargedDamage(int32 BaseDamage, float Multiplier)
	{
		return FMath::Max(1, FMath::RoundToInt(BaseDamage * Multiplier));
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
