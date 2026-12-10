#include "Combat/LTBattleManager.h"
#include "Combat/LTBattleArena.h"
#include "Combat/LTCombatantComponent.h"
#include "Combat/LTCombatMath.h"
#include "Combat/LTLeveling.h"
#include "Blueprint/UserWidget.h"
#include "Engine/CurveTable.h"
#include "Engine/DataTable.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ALTBattleManager::ALTBattleManager()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

bool ALTBattleManager::StartBattle(APawn* Hero, const TArray<FName>& EnemyRows, ALTBattleArena* Arena, AActor* OverworldEnemy)
{
	return false;
}

void ALTBattleManager::SubmitAttack(ULTCombatantComponent* Target)
{
}

void ALTBattleManager::SubmitDefend()
{
}

TArray<ULTCombatantComponent*> ALTBattleManager::GetTurnPreview(int32 Count) const
{
	return {};
}

TArray<ULTCombatantComponent*> ALTBattleManager::GetLivingEnemies() const
{
	return {};
}

ULTCombatantComponent* ALTBattleManager::GetHeroCombatant() const
{
	return nullptr;
}

ELTBattleState ALTBattleManager::GetState() const
{
	return State;
}

bool ALTBattleManager::IsEncounterImmune() const
{
	return false;
}

void ALTBattleManager::FinishBattle()
{
}

int32 ALTBattleManager::SumExperience(const TArray<ULTCombatantComponent*>& Enemies)
{
	return 0;
}

void ALTBattleManager::AdvanceTurn()
{
}

void ALTBattleManager::ExecuteEnemyTurn()
{
}

void ALTBattleManager::ResolveAttack(ULTCombatantComponent* Attacker, ULTCombatantComponent* Target)
{
}

bool ALTBattleManager::CheckOutcome()
{
	return false;
}

void ALTBattleManager::SetPlayerBattleInput(bool bInBattle)
{
}
