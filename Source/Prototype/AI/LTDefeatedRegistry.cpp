#include "AI/LTDefeatedRegistry.h"

int32 FLTDefeatedRegistry::Reset()
{
	const int32 Count = Ids.Num();
	Ids.Reset();
	return Count;
}

void ULTWorldStateSubsystem::MarkDefeated(FName EnemyId)
{
	Registry.Mark(EnemyId);
}

bool ULTWorldStateSubsystem::IsDefeated(FName EnemyId) const
{
	return Registry.Contains(EnemyId);
}

int32 ULTWorldStateSubsystem::ResetDefeatedEnemies()
{
	const int32 Count = Registry.Reset();
	OnEnemiesReset.Broadcast();
	return Count;
}
