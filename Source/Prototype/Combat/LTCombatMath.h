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

	/** Defeat hat Vorrang vor Victory. */
	PROTOTYPE_API ELTBattleOutcome EvaluateOutcome(const TArray<FLTCombatStats>& Heroes, const TArray<FLTCombatStats>& Enemies);
}
