#include "Combat/LTCombatantComponent.h"
#include "Combat/LTCombatMath.h"
#include "Combat/LTLeveling.h"
#include "Items/LTEquipmentComponent.h"
#include "Engine/CurveTable.h"

DEFINE_LOG_CATEGORY_STATIC(LogLTCombatant, Log, All);

ULTCombatantComponent::ULTCombatantComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

int32 ULTCombatantComponent::ReceiveDamage(int32 Amount)
{
	if (!IsAlive() || Amount <= 0)
	{
		return 0;
	}

	const int32 Dealt = FMath::Min(Amount, Stats.HP);
	Stats.HP -= Dealt;
	OnHealthChanged.Broadcast(Stats.HP, Stats.MaxHP);

	if (!IsAlive())
	{
		OnDied.Broadcast();
	}
	return Dealt;
}

bool ULTCombatantComponent::IsAlive() const
{
	return Stats.HP > 0;
}

void ULTCombatantComponent::InitFromEnemyRow(const FLTEnemyRow& Row)
{
	Stats = Row.Stats;
	Stats.HP = Stats.MaxHP;
	DisplayName = Row.DisplayName;
	ExperienceReward = Row.ExperienceReward;
	Weakness = Row.Weakness;
	Resistance = Row.Resistance;
	SpecialChance = Row.SpecialChance;
	ChargeMultiplier = Row.ChargeMultiplier;
	EnrageThreshold = Row.EnrageThreshold;
	EnrageStrengthBonus = Row.EnrageStrengthBonus;
	EnrageSpecialChance = Row.EnrageSpecialChance;
	EnrageWeakness = Row.EnrageWeakness;
	EnrageResistance = Row.EnrageResistance;
	bCharging = false;
	bEnraged = false;
}

ELTEnemyAction ULTCombatantComponent::NextEnemyAction(float Roll)
{
	if (bCharging)
	{
		bCharging = false;
		return ELTEnemyAction::ChargedStrike;
	}
	const ELTEnemyAction Action = LTCombatMath::ChooseEnemyAction(SpecialChance, Roll);
	bCharging = Action == ELTEnemyAction::Charge;
	return Action;
}

bool ULTCombatantComponent::TryEnrage()
{
	if (bEnraged || EnrageThreshold <= 0.f || !IsAlive() || Stats.HP > Stats.MaxHP * EnrageThreshold)
	{
		return false;
	}
	bEnraged = true;
	Stats.Strength = FMath::RoundToInt(Stats.Strength * (1.f + EnrageStrengthBonus));
	SpecialChance = EnrageSpecialChance;
	Weakness = EnrageWeakness;
	Resistance = EnrageResistance;
	return true;
}

void ULTCombatantComponent::ApplyHeroLevel(int32 Level, UCurveTable* Growth)
{
	if (!Growth)
	{
		UE_LOG(LogLTCombatant, Warning, TEXT("ApplyHeroLevel: no growth curve table set on %s"), *GetNameSafe(GetOwner()));
		return;
	}
	LTLeveling::ApplyLevelStats(Stats, Level, *Growth);
	// Basiswerte wurden neu gesetzt: Ausrüstungsbonus neu aufschlagen.
	if (ULTEquipmentComponent* Equipment = GetOwner() ? GetOwner()->FindComponentByClass<ULTEquipmentComponent>() : nullptr)
	{
		Equipment->ResetAppliedBonusOn(*this);
		Stats.HP = Stats.MaxHP;
		Stats.MP = Stats.MaxMP;
	}
	OnHealthChanged.Broadcast(Stats.HP, Stats.MaxHP);
}

bool ULTCombatantComponent::SpendMP(int32 Cost)
{
	if (Cost < 0 || Stats.MP < Cost)
	{
		return false;
	}
	Stats.MP -= Cost;
	OnManaChanged.Broadcast(Stats.MP, Stats.MaxMP);
	return true;
}

void ULTCombatantComponent::BroadcastStats()
{
	OnHealthChanged.Broadcast(Stats.HP, Stats.MaxHP);
	OnManaChanged.Broadcast(Stats.MP, Stats.MaxMP);
}
