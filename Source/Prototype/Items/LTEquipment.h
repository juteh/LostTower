#pragma once

#include "CoreMinimal.h"
#include "Combat/LTCombatTypes.h"

class UDataTable;

/** Ausrüstungsboni: summieren, auf Werte anwenden, als Text formatieren. */
namespace LTEquipment
{
	/** Summe der Boni aller angelegten Teile. Unbekannte Ids werden ignoriert. */
	PROTOTYPE_API FLTStatBonus SumBonus(const UDataTable& Table, const TMap<ELTEquipSlot, FName>& Equipped);

	/** Addiert Sign * Bonus auf Stärke, Magie, Verteidigung, Geschwindigkeit, MaxHP, MaxMP – ohne zu klemmen. */
	PROTOTYPE_API void AddBonus(FLTCombatStats& Stats, const FLTStatBonus& Bonus, int32 Sign);

	/** HP = Min(HP, MaxHP), MP = Clamp(MP, 0, MaxMP). */
	PROTOTYPE_API void ClampVitals(FLTCombatStats& Stats);

	/** "ST +5, MA +3" in der Reihenfolge ST, MA, VE, GE, HP, MP; ohne Bonus "keine Boni". */
	PROTOTYPE_API FString FormatBonus(const FLTStatBonus& Bonus);
}
