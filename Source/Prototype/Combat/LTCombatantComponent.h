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

	/** Übernimmt Werte und Boss-Daten der Zeile und setzt Aufladung/Wut zurück. */
	void InitFromEnemyRow(const FLTEnemyRow& Row);

	/** Sammelt der Gegner gerade Kraft? Dann ist der nächste Zug ein ChargedStrike. */
	UPROPERTY(BlueprintReadOnly, Category = "Combat|Boss")
	bool bCharging = false;

	/** Wut (Phase 2) ist eingetreten. */
	UPROPERTY(BlueprintReadOnly, Category = "Combat|Boss")
	bool bEnraged = false;

	/** Nächste Gegneraktion; Roll in [0,1). Nach Charge folgt immer ChargedStrike. */
	ELTEnemyAction NextEnemyAction(float Roll);

	/** Einmalig: lebt und HP ≤ Schwelle·MaxHP → Wut anwenden, true. Sonst false. */
	bool TryEnrage();

	float GetChargeMultiplier() const { return ChargeMultiplier; }

private:
	float SpecialChance = 0.f;
	float ChargeMultiplier = 2.f;
	float EnrageThreshold = 0.f;
	float EnrageStrengthBonus = 0.f;
	float EnrageSpecialChance = 0.f;
	ELTElement EnrageWeakness = ELTElement::None;
	ELTElement EnrageResistance = ELTElement::None;

public:

	/** Setzt die Werte des Helden auf das angegebene Level aus der Curve Table. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void ApplyHeroLevel(int32 Level, UCurveTable* Growth);
};
