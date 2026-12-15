#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LTDefeatedRegistry.generated.h"

class APawn;
class ULTSaveGame;

/** Menge besiegter Overworld-Gegner (Id = Actor-Name im Level). */
struct LOSTTOWER_API FLTDefeatedRegistry
{
	TSet<FName> Ids;

	void Mark(FName Id) { Ids.Add(Id); }
	bool Contains(FName Id) const { return Ids.Contains(Id); }
	/** Leert die Menge und liefert die Anzahl der zurückgesetzten Gegner. */
	int32 Reset();
	TArray<FName> ToArray() const { return Ids.Array(); }
	void SetFrom(const TArray<FName>& InIds) { Ids = TSet<FName>(InIds); }
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLTOnEnemiesReset);

/**
 * Spielsitzungs-Zustand: besiegte Weltgegner, Speichern am Lagerfeuer und Neustart nach Niederlage.
 * Überlebt OpenLevel (GameInstance), daher auch Träger des "nach dem Laden wiederherstellen"-Auftrags.
 */
UCLASS()
class LOSTTOWER_API ULTWorldStateSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "World State")
	void MarkDefeated(FName EnemyId);

	UFUNCTION(BlueprintPure, Category = "World State")
	bool IsDefeated(FName EnemyId) const;

	/** Alle besiegten Gegner kehren zurück (Rast am Lagerfeuer). Liefert die Anzahl. */
	UFUNCTION(BlueprintCallable, Category = "World State")
	int32 ResetDefeatedEnemies();

	/** Truhe einmalig geöffnet (Id = Actor-Name). Rast setzt das nicht zurück. */
	UFUNCTION(BlueprintCallable, Category = "World State")
	void MarkChestOpened(FName ChestId) { OpenedChests.Mark(ChestId); }

	UFUNCTION(BlueprintPure, Category = "World State")
	bool IsChestOpened(FName ChestId) const { return OpenedChests.Contains(ChestId); }

	/** Schreibt Held, Level, Lagerfeuer, Besiegt-Liste und geöffnete Truhen in den Slot. */
	UFUNCTION(BlueprintCallable, Category = "World State")
	bool SaveAtCampfire(FName CampfireId, APawn* Hero);

	UFUNCTION(BlueprintPure, Category = "World State")
	bool HasSave() const;

	/** Niederlage: mit Spielstand am letzten Lagerfeuer neu starten, sonst aktuelles Level neu laden. */
	UFUNCTION(BlueprintCallable, Category = "World State", meta = (WorldContext = "WorldContext"))
	void RestartFromLastSave(const UObject* WorldContext);

	UPROPERTY(BlueprintAssignable, Category = "World State")
	FLTOnEnemiesReset OnEnemiesReset;

private:
	void HandlePostWorldInit(UWorld* World, const UWorld::InitializationValues IVS);
	void HandleWorldBeginPlay(TWeakObjectPtr<UWorld> World);
	void RestoreHero(UWorld& World);

	FLTDefeatedRegistry Registry;
	FLTDefeatedRegistry OpenedChests;

	UPROPERTY()
	TObjectPtr<ULTSaveGame> PendingRestore;

	FDelegateHandle PostWorldInitHandle;
};
