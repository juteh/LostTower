#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "LTCombatTypes.generated.h"

class UTexture2D;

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

UENUM(BlueprintType)
enum class ELTElement : uint8
{
	None,
	Fire,
	Ice,
	Lightning
};

/** Aktion eines Gegners in seinem Zug. */
UENUM(BlueprintType)
enum class ELTEnemyAction : uint8
{
	Attack,
	/** Kraft sammeln (Vorwarnung), kein Schaden. */
	Charge,
	/** Aufgeladener Schlag im Zug nach Charge. */
	ChargedStrike
};

UENUM(BlueprintType)
enum class ELTTechniqueKind : uint8
{
	Physical,
	Magic
};

UENUM(BlueprintType)
enum class ELTTargetScope : uint8
{
	SingleEnemy,
	AllEnemies
};

UENUM(BlueprintType)
enum class ELTItemEffect : uint8
{
	RestoreHP,
	RestoreMP,
	/** Amount = Prozent der MaxHP. Wirkt nur bei HP == 0. */
	Revive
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

	/** Treffer mit diesem Element machen doppelten Schaden. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy")
	ELTElement Weakness = ELTElement::None;

	/** Treffer mit diesem Element machen halben Schaden. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy")
	ELTElement Resistance = ELTElement::None;

	/** z. B. Boss: Flucht nicht möglich. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy")
	bool bBlocksFlee = false;

	/** Chance (0–1) pro Zug, statt anzugreifen Kraft zu sammeln. 0 = greift immer an. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss", meta = (ClampMin = "0", ClampMax = "1"))
	float SpecialChance = 0.f;

	/** Schadensfaktor des aufgeladenen Schlags im Zug nach dem Kraftsammeln. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss", meta = (ClampMin = "1"))
	float ChargeMultiplier = 2.f;

	/** Anteil der Max-HP, ab dem (≤) der Gegner einmalig in Wut gerät. 0 = nie. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss", meta = (ClampMin = "0", ClampMax = "1"))
	float EnrageThreshold = 0.f;

	/** Stärke-Zuwachs in Wut als Anteil (0,3 = +30 %). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss", meta = (ClampMin = "0"))
	float EnrageStrengthBonus = 0.f;

	/** Spezialchance in Wut (ersetzt SpecialChance). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss", meta = (ClampMin = "0", ClampMax = "1"))
	float EnrageSpecialChance = 0.f;

	/** Neue Schwäche in Wut. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss")
	ELTElement EnrageWeakness = ELTElement::None;

	/** Neue Resistenz in Wut. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss")
	ELTElement EnrageResistance = ELTElement::None;
};

/** Zeile in DT_Techniques. */
USTRUCT(BlueprintType)
struct FLTTechniqueRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Technique")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Technique")
	ELTTechniqueKind Kind = ELTTechniqueKind::Physical;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Technique")
	ELTElement Element = ELTElement::None;

	/** Multiplikator auf Angriffswert * 2. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Technique")
	float Power = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Technique")
	int32 MPCost = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Technique")
	ELTTargetScope Scope = ELTTargetScope::SingleEnemy;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Technique")
	int32 UnlockLevel = 1;

	/** Menü-Icon. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Technique")
	TSoftObjectPtr<UTexture2D> Icon;
};

/** Zeile in DT_Items. */
USTRUCT(BlueprintType)
struct FLTItemRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	ELTItemEffect Effect = ELTItemEffect::RestoreHP;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	int32 Amount = 0;

	/** Menü-Icon. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	TSoftObjectPtr<UTexture2D> Icon;
};

/** Ausrüstungsslots des Helden. */
UENUM(BlueprintType)
enum class ELTEquipSlot : uint8
{
	Weapon,
	Shield,
	Helmet,
	Armor,
	Accessory
};

/** Wertebonus aus Ausrüstung. */
USTRUCT(BlueprintType)
struct FLTStatBonus
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bonus")
	int32 Strength = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bonus")
	int32 Magic = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bonus")
	int32 Defense = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bonus")
	int32 Speed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bonus")
	int32 MaxHP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bonus")
	int32 MaxMP = 0;
};

/** Zeile in DT_Equipment. */
USTRUCT(BlueprintType)
struct FLTEquipmentRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	ELTEquipSlot Slot = ELTEquipSlot::Weapon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	int32 Strength = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	int32 Magic = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	int32 Defense = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	int32 Speed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	int32 MaxHP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	int32 MaxMP = 0;

	/** Menü-Icon. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	TSoftObjectPtr<UTexture2D> Icon;

	FLTStatBonus ToBonus() const
	{
		FLTStatBonus Bonus;
		Bonus.Strength = Strength;
		Bonus.Magic = Magic;
		Bonus.Defense = Defense;
		Bonus.Speed = Speed;
		Bonus.MaxHP = MaxHP;
		Bonus.MaxMP = MaxMP;
		return Bonus;
	}
};
