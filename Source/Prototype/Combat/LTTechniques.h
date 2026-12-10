#pragma once

#include "CoreMinimal.h"
#include "Combat/LTCombatTypes.h"

class UDataTable;

/** Freischaltung von Techniken (DT_Techniques, RowStruct FLTTechniqueRow). */
namespace LTTechniques
{
	/** Zeilen mit UnlockLevel <= Level, sortiert nach UnlockLevel, bei Gleichstand in Tabellenreihenfolge. */
	PROTOTYPE_API TArray<FName> Available(const UDataTable& Table, int32 Level);
}
