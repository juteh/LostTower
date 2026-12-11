#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LTDefeatedRegistry.generated.h"

/** Menge besiegter Overworld-Gegner (Id = Actor-Name im Level). */
struct PROTOTYPE_API FLTDefeatedRegistry
{
	TSet<FName> Ids;

	void Mark(FName Id) { Ids.Add(Id); }
	bool Contains(FName Id) const { return Ids.Contains(Id); }
	/** Leert die Menge und liefert die Anzahl der zurückgesetzten Gegner. */
	int32 Reset();
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLTOnEnemiesReset);

/** Merkt sich für die ganze Spielsitzung, welche Weltgegner besiegt sind. Das Lagerfeuer ruft ResetDefeatedEnemies. */
UCLASS()
class PROTOTYPE_API ULTWorldStateSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "World State")
	void MarkDefeated(FName EnemyId);

	UFUNCTION(BlueprintPure, Category = "World State")
	bool IsDefeated(FName EnemyId) const;

	/** Alle besiegten Gegner kehren zurück (Rast am Lagerfeuer). Liefert die Anzahl. */
	UFUNCTION(BlueprintCallable, Category = "World State")
	int32 ResetDefeatedEnemies();

	UPROPERTY(BlueprintAssignable, Category = "World State")
	FLTOnEnemiesReset OnEnemiesReset;

private:
	FLTDefeatedRegistry Registry;
};
