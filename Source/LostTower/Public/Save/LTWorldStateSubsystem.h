#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Save/LTSave.h"
#include "LTWorldStateSubsystem.generated.h"

class AActor;
class APawn;
class ULTSaveGame;

/** Welt-Ids: "<MapName>.<ActorName>", damit gleiche Actor-Namen in verschiedenen Maps sich nicht überschreiben. */
namespace LTWorldIds
{
	/** Ohne MapName nur der Actor-Name. */
	LOSTTOWER_API FName MakeId(FStringView MapName, FName ActorName);

	/** Id des Actors in seiner aktuellen Map (ohne PIE-Präfix). */
	LOSTTOWER_API FName ForActor(const AActor& Actor);
}

/** Map-Wechsel über Zonen-Tore. */
namespace LTTravel
{
	/** OpenLevel-Option für den Ankunftspunkt ("Portal=<Tag>", wählt PlayerStart mit diesem PlayerStartTag); leer ohne Tag. */
	LOSTTOWER_API FString MakeOptions(FName ArrivalTag);
	/** true, wenn das Map-Paket existiert; ein PIE-Präfix (UEDPIE_<n>_) im Namen wird ignoriert. */
	LOSTTOWER_API bool MapPackageExists(const FString& LongPackageName);
}

/**
 * Menge von Welt-Ids (siehe LTWorldIds), z. B. besiegte Gegner oder geöffnete Truhen.
 *
 * Achtung Level-Design: Die Id enthält den internen Actor-Namen (GetFName, z. B. "BP_Chest_C_1"), nicht das Label im Outliner.
 * Wird ein Gegner, eine Truhe oder ein Lagerfeuer gelöscht und neu platziert oder dupliziert, bekommt er einen neuen
 * Namen – vorhandene Spielstände erkennen ihn dann nicht mehr (Truhe wieder voll, Gegner wieder da, Respawn am Level-Start).
 * Platzierte Actors deshalb verschieben statt neu anlegen, sobald Spielstände erhalten bleiben sollen.
 */
struct LOSTTOWER_API FLTIdSet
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

	/**
	 * Zonenwechsel: Held erfassen, Zielmap mit "Portal=<ArrivalTag>" öffnen (PlayerStart mit diesem Tag),
	 * nach dem Laden Held ohne Teleport wiederherstellen. False ohne Held/Komponenten oder ohne Ziel.
	 */
	bool TravelToZone(APawn* Hero, TSoftObjectPtr<UWorld> TargetMap, FName ArrivalTag);

	/** Zonenwechsel läuft (Held erfasst, Zielmap noch nicht begonnen). */
	bool IsTravelling() const { return PendingTravel.IsSet(); }

private:
	void HandlePostWorldInit(UWorld* World, const UWorld::InitializationValues IVS);
	void HandleWorldBeginPlay(TWeakObjectPtr<UWorld> World);
	void RestoreHero(UWorld& World);

	/** Heldenwerte auf den Spieler-Pawn der Welt anwenden. False, wenn Held/Komponenten/HeroGrowth fehlen. */
	bool ApplyHeroSave(UWorld& World, const FLTHeroSave& HeroSave);

	/** Heldenzustand während eines Zonenwechsels (kein UPROPERTY nötig: enthält keine UObject-Referenzen). */
	TOptional<FLTHeroSave> PendingTravel;

	FLTIdSet DefeatedEnemies;
	FLTIdSet OpenedChests;

	UPROPERTY()
	TObjectPtr<ULTSaveGame> PendingRestore;

	FDelegateHandle PostWorldInitHandle;
};
