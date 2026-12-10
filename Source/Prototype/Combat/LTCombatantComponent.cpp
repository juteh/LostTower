#include "Combat/LTCombatantComponent.h"
#include "Combat/LTLeveling.h"
#include "Engine/CurveTable.h"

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
}

void ULTCombatantComponent::ApplyHeroLevel(int32 Level, UCurveTable* Growth)
{
	if (!Growth)
	{
		UE_LOG(LogTemp, Warning, TEXT("ApplyHeroLevel: no growth curve table set on %s"), *GetNameSafe(GetOwner()));
		return;
	}
	LTLeveling::ApplyLevelStats(Stats, Level, *Growth);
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
