#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LTOverworldEnemyComponent.generated.h"

class AAIController;
class ALTBattleManager;

/** Daten und Zustände eines Overworld-Gegners: Patrouille, Heimkehr, Kampfpause, besiegt. */
UCLASS(ClassGroup = (LostTower), meta = (BlueprintSpawnableComponent))
class LOSTTOWER_API ULTOverworldEnemyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULTOverworldEnemyComponent();

	/** Wegpunkte (z. B. TargetPoints) in Reihenfolge. Leer = Gegner wartet an seinem Startpunkt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Patrol")
	TArray<TObjectPtr<AActor>> PatrolPoints;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Patrol")
	float PatrolWaitSeconds = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perception")
	float SightRadius = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perception")
	float LoseSightRadius = 1500.0f;

	/** Weiter als das von Home und jedem Patrouillenpunkt entfernt -> aufgeben. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chase")
	float LeashDistance = 2000.0f;

	/** Ziel weiter als das entfernt -> aufgeben. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chase")
	float LoseDistance = 1600.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "State")
	FVector HomeLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "State")
	int32 PatrolIndex = INDEX_NONE;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "State")
	bool bDefeated = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "State")
	bool bReturning = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "State")
	bool bBattlePaused = false;

	/** Stabile Id für die Besiegt-Liste (Actor-Name im Level). */
	UFUNCTION(BlueprintPure, Category = "Overworld Enemy")
	FName GetEnemyId() const;

	/** Nach Sieg: merken, verstecken, Kollision und KI aus. */
	UFUNCTION(BlueprintCallable, Category = "Overworld Enemy")
	void SetDefeated();

	/** Nach Reset: zurück an Home, sichtbar, KI neu starten. */
	UFUNCTION(BlueprintCallable, Category = "Overworld Enemy")
	void Revive();

	/** Ziel vergessen und heimkehren (Aufgeben oder nach Flucht). */
	UFUNCTION(BlueprintCallable, Category = "Overworld Enemy")
	void ReturnHome();

	/** Heimkehr beendet (Home erreicht). */
	UFUNCTION(BlueprintCallable, Category = "Overworld Enemy")
	void FinishReturn();

	/** Schaltet auf den nächsten Wegpunkt; ohne Wegpunkte HomeLocation. */
	FVector AdvancePatrol();

	/** Punkte, von denen aus die Leine gemessen wird: HomeLocation und alle gültigen Patrouillenpunkte. */
	TArray<FVector> GetLeashAnchors() const;

	/** Encounter-Immunität des Kampfmanagers aktiv? */
	bool IsEncounterImmune() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleBattleStarted();

	UFUNCTION()
	void HandleReturnedToWorld();

	UFUNCTION()
	void HandleEnemiesReset();

	AAIController* GetAIController() const;
	void SetPresentInWorld(bool bPresent);

	UPROPERTY()
	TObjectPtr<ALTBattleManager> BattleManager;
};
