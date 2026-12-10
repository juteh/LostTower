#pragma once

#include "CoreMinimal.h"
#include "Combat/LTCombatTypes.h"

class UCurveTable;

/**
 * Leveling über eine Curve Table mit den Zeilen
 * XPTotal, MaxHP, MaxMP, Strength, Magic, Defense, Speed (Key = Level).
 */
namespace LTLeveling
{
	constexpr int32 MaxLevel = 10;

	/** Setzt Level und alle Werte auf die Kurvenwerte; HP/MP auf Maximum. */
	PROTOTYPE_API void ApplyLevelStats(FLTCombatStats& Stats, int32 Level, const UCurveTable& Growth);

	/** Fügt EP hinzu und gibt die Anzahl der Level-Ups zurück. HP/MP steigen um die Differenz der Maximalwerte. */
	PROTOTYPE_API int32 AddExperience(FLTCombatStats& Stats, int32 Amount, const UCurveTable& Growth);
}
