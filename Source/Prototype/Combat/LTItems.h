#pragma once

#include "CoreMinimal.h"
#include "Combat/LTCombatTypes.h"

/** Wirkung von Verbrauchsitems auf Kampfwerte. */
namespace LTItems
{
	/**
	 * Wendet das Item an und gibt die tatsächlich wiederhergestellte Menge zurück (0 = keine Wirkung).
	 * RestoreHP/RestoreMP nur bei HP > 0, gedeckelt auf das Maximum.
	 * Revive nur bei HP == 0: HP = Max(1, RoundToInt(MaxHP * Amount / 100)).
	 */
	PROTOTYPE_API int32 Apply(FLTCombatStats& Stats, const FLTItemRow& Item);
}
