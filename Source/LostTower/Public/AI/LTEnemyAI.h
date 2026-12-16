#pragma once

#include "CoreMinimal.h"

/** Reine Entscheidungsregeln der Overworld-Gegner (Patrouille, Aufgeben, Wahrnehmung). */
namespace LTEnemyAI
{
	/** Blackboard-Keys von BB_OverworldEnemy. */
	namespace Keys
	{
		inline const FName TargetActor(TEXT("TargetActor"));
		inline const FName HomeLocation(TEXT("HomeLocation"));
		inline const FName PatrolLocation(TEXT("PatrolLocation"));
		inline const FName Returning(TEXT("bReturning"));
	}

	/** Nächster Wegpunkt mit Umlauf. Num <= 0 -> INDEX_NONE; Current außerhalb von 0..Num-1 -> 0. */
	LOSTTOWER_API int32 NextPatrolIndex(int32 Current, int32 Num);

	/**
	 * Aufgeben, wenn der Gegner (2D) weiter als LeashDistance von jedem Leinen-Anker (Home und Patrouillenpunkte)
	 * oder weiter als LoseDistance vom Ziel entfernt ist. Ohne Anker gilt nur LoseDistance.
	 */
	LOSTTOWER_API bool ShouldGiveUp(TConstArrayView<FVector> LeashAnchors, const FVector& Self, const FVector& Target, float LeashDistance, float LoseDistance);

	/** Sichtungen ignorieren bei Heimkehr, besiegt, Kampfpause oder Encounter-Immunität. */
	LOSTTOWER_API bool ShouldIgnoreSighting(bool bReturning, bool bDefeated, bool bBattlePaused, bool bImmune);
}
