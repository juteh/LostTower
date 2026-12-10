#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/LTCombatTypes.h"
#include "Combat/LTTurnQueue.h"
#include "LTBattleManager.generated.h"

class ULTCombatantComponent;
class ALTBattleArena;
class UDataTable;
class UCurveTable;
class UUserWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLTOnBattleStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLTOnTurnStarted, ULTCombatantComponent*, Actor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLTOnDamageDealt, ULTCombatantComponent*, Target, int32, Amount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FLTOnBattleEnded, bool, bVictory, int32, ExperienceGained, int32, LevelsGained);

/** Steuert einen rundenbasierten Kampf. Einmal pro Level platzieren. */
UCLASS()
class PROTOTYPE_API ALTBattleManager : public AActor
{
	GENERATED_BODY()

public:
	ALTBattleManager();

	// --- Konfiguration ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	TObjectPtr<UDataTable> EnemyTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	TObjectPtr<UCurveTable> HeroGrowth;

	/** Muss eine ULTCombatantComponent besitzen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	TSubclassOf<AActor> BattleEnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	TSubclassOf<UUserWidget> BattleHUDClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	float EnemyTurnDelay = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	float CameraBlendTime = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Battle")
	float PostBattleImmunitySeconds = 3.0f;

	// --- Delegates ---

	UPROPERTY(BlueprintAssignable, Category = "Battle")
	FLTOnBattleStarted OnBattleStarted;

	UPROPERTY(BlueprintAssignable, Category = "Battle")
	FLTOnTurnStarted OnTurnStarted;

	UPROPERTY(BlueprintAssignable, Category = "Battle")
	FLTOnDamageDealt OnDamageDealt;

	UPROPERTY(BlueprintAssignable, Category = "Battle")
	FLTOnBattleEnded OnBattleEnded;

	// --- API ---

	/** false, wenn bereits ein Kampf läuft oder Immunität aktiv ist. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	bool StartBattle(APawn* Hero, const TArray<FName>& EnemyRows, ALTBattleArena* Arena, AActor* OverworldEnemy);

	UFUNCTION(BlueprintCallable, Category = "Battle")
	void SubmitAttack(ULTCombatantComponent* Target);

	UFUNCTION(BlueprintCallable, Category = "Battle")
	void SubmitDefend();

	UFUNCTION(BlueprintPure, Category = "Battle")
	TArray<ULTCombatantComponent*> GetTurnPreview(int32 Count) const;

	UFUNCTION(BlueprintPure, Category = "Battle")
	TArray<ULTCombatantComponent*> GetLivingEnemies() const;

	UFUNCTION(BlueprintPure, Category = "Battle")
	ULTCombatantComponent* GetHeroCombatant() const;

	UFUNCTION(BlueprintPure, Category = "Battle")
	ELTBattleState GetState() const;

	UFUNCTION(BlueprintPure, Category = "Battle")
	bool IsEncounterImmune() const;

	/** Nach Sieg: zurück in die Welt. Nach Niederlage: Level neu laden. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void FinishBattle();

	static int32 SumExperience(const TArray<ULTCombatantComponent*>& Enemies);

private:
	void AdvanceTurn();
	void ExecuteEnemyTurn();
	void ResolveAttack(ULTCombatantComponent* Attacker, ULTCombatantComponent* Target);
	/** true, wenn der Kampf damit beendet ist. */
	bool CheckOutcome();
	void SetPlayerBattleInput(bool bInBattle);

	ELTBattleState State = ELTBattleState::Idle;

	FLTTurnQueue Queue;
	FRandomStream Stream;

	/** Index = Queue-Id. 0 = Held. */
	UPROPERTY()
	TArray<TObjectPtr<ULTCombatantComponent>> Combatants;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> SpawnedEnemies;

	UPROPERTY()
	TObjectPtr<APawn> HeroPawn;

	UPROPERTY()
	TObjectPtr<ALTBattleArena> CurrentArena;

	UPROPERTY()
	TObjectPtr<AActor> CurrentOverworldEnemy;

	UPROPERTY()
	TObjectPtr<UUserWidget> BattleHUD;

	UPROPERTY()
	TObjectPtr<ULTCombatantComponent> CurrentActor;

	FTransform SavedHeroTransform;
	double ImmunityEndTime = -1.0;
	FTimerHandle EnemyTurnTimer;
};
