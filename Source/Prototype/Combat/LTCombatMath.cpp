#include "Combat/LTCombatMath.h"

namespace LTCombatMath
{
	int32 PhysicalDamage(int32 Strength, int32 Defense, bool bTargetDefending, float Variance)
	{
		return 0;
	}

	float RollVariance(FRandomStream& Stream)
	{
		return 0.f;
	}

	ELTBattleOutcome EvaluateOutcome(const TArray<FLTCombatStats>& Heroes, const TArray<FLTCombatStats>& Enemies)
	{
		return ELTBattleOutcome::Ongoing;
	}
}
