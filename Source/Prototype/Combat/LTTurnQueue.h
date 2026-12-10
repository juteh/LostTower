#pragma once

#include "CoreMinimal.h"

/**
 * Geschwindigkeitsbasierte Zugreihenfolge (CTB).
 * Jeder Teilnehmer handelt alle Delay(Speed) Zeiteinheiten.
 * Gleichstand: höhere Speed zuerst, dann kleinere Id.
 */
class PROTOTYPE_API FLTTurnQueue
{
public:
	void Add(int32 Id, int32 Speed);
	void Remove(int32 Id);

	/** Id des nächsten Teilnehmers; plant ihn neu ein. INDEX_NONE wenn leer. */
	int32 PopNext();

	/** Die nächsten Count Züge, ohne die Queue zu verändern. */
	TArray<int32> Preview(int32 Count) const;

	static int32 Delay(int32 Speed);

private:
	struct FEntry
	{
		int32 Id = INDEX_NONE;
		int32 Speed = 1;
		int32 NextTime = 0;
	};

	TArray<FEntry> Entries;
};
