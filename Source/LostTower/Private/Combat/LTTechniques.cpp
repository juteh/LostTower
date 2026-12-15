#include "Combat/LTTechniques.h"
#include "Engine/DataTable.h"

namespace LTTechniques
{
	TArray<FName> Available(const UDataTable& Table, int32 Level)
	{
		struct FEntry
		{
			FName Id;
			int32 UnlockLevel = 1;
		};

		TArray<FEntry> Entries;
		for (const TPair<FName, uint8*>& Pair : Table.GetRowMap())
		{
			const FLTTechniqueRow* Row = reinterpret_cast<const FLTTechniqueRow*>(Pair.Value);
			if (Row && Row->UnlockLevel <= Level)
			{
				Entries.Add({ Pair.Key, Row->UnlockLevel });
			}
		}

		// Stabil: bei gleichem UnlockLevel bleibt die Tabellenreihenfolge erhalten.
		Algo::StableSortBy(Entries, &FEntry::UnlockLevel);

		TArray<FName> Result;
		for (const FEntry& Entry : Entries)
		{
			Result.Add(Entry.Id);
		}
		return Result;
	}
}
