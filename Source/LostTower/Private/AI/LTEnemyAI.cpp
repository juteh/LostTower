#include "AI/LTEnemyAI.h"

int32 LTEnemyAI::NextPatrolIndex(int32 Current, int32 Num)
{
	if (Num <= 0)
	{
		return INDEX_NONE;
	}
	if (Current < 0 || Current >= Num)
	{
		return 0;
	}
	return (Current + 1) % Num;
}

bool LTEnemyAI::ShouldGiveUp(TConstArrayView<FVector> LeashAnchors, const FVector& Self, const FVector& Target, float LeashDistance, float LoseDistance)
{
	if (FVector::Dist2D(Self, Target) > LoseDistance)
	{
		return true;
	}
	if (LeashAnchors.IsEmpty())
	{
		return false;
	}
	for (const FVector& Anchor : LeashAnchors)
	{
		if (FVector::Dist2D(Self, Anchor) <= LeashDistance)
		{
			return false;
		}
	}
	return true;
}

bool LTEnemyAI::ShouldIgnoreSighting(bool bReturning, bool bDefeated, bool bBattlePaused, bool bImmune)
{
	return bReturning || bDefeated || bBattlePaused || bImmune;
}
