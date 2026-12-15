#include "Combat/LTTurnQueue.h"

namespace
{
	/** Index des Eintrags, der als Nächstes dran ist (kleinster Zeitpunkt, dann höhere Speed, dann kleinere Id). */
	template <typename EntryType>
	int32 FindNextIndex(const TArray<EntryType>& Entries)
	{
		int32 Best = INDEX_NONE;
		for (int32 i = 0; i < Entries.Num(); ++i)
		{
			if (Best == INDEX_NONE)
			{
				Best = i;
				continue;
			}
			const EntryType& A = Entries[i];
			const EntryType& B = Entries[Best];
			if (A.NextTime != B.NextTime)
			{
				if (A.NextTime < B.NextTime) { Best = i; }
			}
			else if (A.Speed != B.Speed)
			{
				if (A.Speed > B.Speed) { Best = i; }
			}
			else if (A.Id < B.Id)
			{
				Best = i;
			}
		}
		return Best;
	}

	/** Gibt die Id des nächsten Eintrags zurück und plant ihn neu ein. */
	template <typename EntryType>
	int32 Advance(TArray<EntryType>& Entries)
	{
		const int32 Index = FindNextIndex(Entries);
		if (Index == INDEX_NONE)
		{
			return INDEX_NONE;
		}
		EntryType& Entry = Entries[Index];
		Entry.NextTime += FLTTurnQueue::Delay(Entry.Speed);
		return Entry.Id;
	}
}

void FLTTurnQueue::Add(int32 Id, int32 Speed)
{
	FEntry Entry;
	Entry.Id = Id;
	Entry.Speed = Speed;
	Entry.NextTime = Delay(Speed);
	Entries.Add(Entry);
}

void FLTTurnQueue::Remove(int32 Id)
{
	Entries.RemoveAll([Id](const FEntry& Entry) { return Entry.Id == Id; });
}

int32 FLTTurnQueue::PopNext()
{
	return Advance(Entries);
}

TArray<int32> FLTTurnQueue::Preview(int32 Count) const
{
	TArray<int32> Result;
	if (Entries.IsEmpty())
	{
		return Result;
	}
	TArray<FEntry> Copy = Entries;
	for (int32 i = 0; i < Count; ++i)
	{
		Result.Add(Advance(Copy));
	}
	return Result;
}

int32 FLTTurnQueue::Delay(int32 Speed)
{
	return FMath::DivideAndRoundUp(1000, FMath::Max(Speed, 1));
}
