#pragma once

#include "CoreMinimal.h"
#include "Combat/LTCombatTypes.h"

/** Reine Kampfregeln ohne Zustand. */
namespace LTCombatMath
{
	/** (Strength*2 - Defense) * Variance, verteidigt halbiert, mindestens 1. */
	PROTOTYPE_API int32 PhysicalDamage(int32 Strength, int32 Defense, bool bTargetDefending, float Variance);

	/** Gleichverteilt in [0.9, 1.1]. */
	PROTOTYPE_API float RollVariance(FRandomStream& Stream);

	/** None → 1.0, Element == Schwäche → 2.0, Element == Resistenz → 0.5. */
	PROTOTYPE_API float ElementMultiplier(ELTElement Attack, ELTElement Weakness, ELTElement Resistance);

	/** (RoundToInt(AttackStat*2*Power) - Defense) * Variance * ElementMult, verteidigt halbiert, mindestens 1. */
	PROTOTYPE_API int32 TechniqueDamage(int32 AttackStat, int32 Defense, float Power, float ElementMult, bool bTargetDefending, float Variance);

	/** Clamp(0.5 + 0.05 * (HeroSpeed - FastestEnemySpeed), 0.2, 0.95). */
	PROTOTYPE_API float FleeChance(int32 HeroSpeed, int32 FastestEnemySpeed);

	/** Roll in [0,1): Roll < SpecialChance → Charge, sonst Attack. */
	PROTOTYPE_API ELTEnemyAction ChooseEnemyAction(float SpecialChance, float Roll);

	/** Max(1, RoundToInt(BaseDamage * Multiplier)). */
	PROTOTYPE_API int32 ChargedDamage(int32 BaseDamage, float Multiplier);

	/** Defeat hat Vorrang vor Victory. */
	PROTOTYPE_API ELTBattleOutcome EvaluateOutcome(const TArray<FLTCombatStats>& Heroes, const TArray<FLTCombatStats>& Enemies);
}
