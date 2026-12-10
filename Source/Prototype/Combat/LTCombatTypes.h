#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "LTCombatTypes.generated.h"

UENUM(BlueprintType)
enum class ELTTeam : uint8
{
	Hero,
	Enemy
};

UENUM(BlueprintType)
enum class ELTBattleOutcome : uint8
{
	Ongoing,
	Victory,
	Defeat
};

UENUM(BlueprintType)
enum class ELTBattleState : uint8
{
	Idle,
	PlayerTurn,
	EnemyTurn,
	Victory,
	Defeat
};

/** Kampfwerte eines Teilnehmers (Held oder Gegner). */
USTRUCT(BlueprintType)
struct FLTCombatStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Level = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Experience = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 MaxHP = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 HP = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 MaxMP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 MP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Strength = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Magic = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Defense = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Speed = 1;
};

/** Zeile in DT_Enemies. */
USTRUCT(BlueprintType)
struct FLTEnemyRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy")
	FLTCombatStats Stats;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy")
	int32 ExperienceReward = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy")
	FLinearColor GrayboxColor = FLinearColor::Red;
};
