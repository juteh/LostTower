#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Combat/LTCombatTypes.h"
#include "LTCombatantComponent.generated.h"

class UCurveTable;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLTOnHealthChanged, int32, HP, int32, MaxHP);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLTOnDied);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLTOnManaChanged, int32, MP, int32, MaxMP);

/** Macht einen Actor kampffähig: Werte, Team, Schaden, Tod. */
UCLASS(ClassGroup = (LostTower), meta = (BlueprintSpawnableComponent))
class PROTOTYPE_API ULTCombatantComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULTCombatantComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	FLTCombatStats Stats;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	ELTTeam Team = ELTTeam::Enemy;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	bool bDefending = false;

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	int32 ExperienceReward = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	ELTElement Weakness = ELTElement::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	ELTElement Resistance = ELTElement::None;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FLTOnHealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FLTOnManaChanged OnManaChanged;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FLTOnDied OnDied;

	/** false (ohne Änderung), wenn MP < Cost. Sonst abziehen und OnManaChanged feuern. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool SpendMP(int32 Cost);

	/** Feuert OnHealthChanged und OnManaChanged mit den aktuellen Werten. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void BroadcastStats();

	/** Zieht HP ab (nicht unter 0) und gibt den tatsächlichen Schaden zurück. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	int32 ReceiveDamage(int32 Amount);

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsAlive() const;

	void InitFromEnemyRow(const FLTEnemyRow& Row);

	/** Setzt die Werte des Helden auf das angegebene Level aus der Curve Table. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void ApplyHeroLevel(int32 Level, UCurveTable* Growth);
};
