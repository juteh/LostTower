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

bool LTEnemyAI::ShouldGiveUp(const FVector& Home, const FVector& Self, const FVector& Target, float LeashDistance, float LoseDistance)
{
	return FVector::Dist2D(Self, Home) > LeashDistance || FVector::Dist2D(Self, Target) > LoseDistance;
}

bool LTEnemyAI::ShouldIgnoreSighting(bool bReturning, bool bDefeated, bool bBattlePaused, bool bImmune)
{
	return bReturning || bDefeated || bBattlePaused || bImmune;
}
