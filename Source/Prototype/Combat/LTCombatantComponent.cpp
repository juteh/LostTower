#include "Combat/LTCombatantComponent.h"
#include "Combat/LTLeveling.h"
#include "Engine/CurveTable.h"

ULTCombatantComponent::ULTCombatantComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

int32 ULTCombatantComponent::ReceiveDamage(int32 Amount)
{
	return 0;
}

bool ULTCombatantComponent::IsAlive() const
{
	return true;
}

void ULTCombatantComponent::InitFromEnemyRow(const FLTEnemyRow& Row)
{
}

void ULTCombatantComponent::ApplyHeroLevel(int32 Level, UCurveTable* Growth)
{
}
