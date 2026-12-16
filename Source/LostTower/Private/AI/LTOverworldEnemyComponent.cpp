#include "AI/LTOverworldEnemyComponent.h"
#include "Save/LTWorldStateSubsystem.h"
#include "AI/LTEnemyAI.h"
#include "Combat/LTBattleManager.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

ULTOverworldEnemyComponent::ULTOverworldEnemyComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

FName ULTOverworldEnemyComponent::GetEnemyId() const
{
	return GetOwner() ? LTWorldIds::ForActor(*GetOwner()) : NAME_None;
}

void ULTOverworldEnemyComponent::BeginPlay()
{
	Super::BeginPlay();
	HomeLocation = GetOwner()->GetActorLocation();

	BattleManager = Cast<ALTBattleManager>(UGameplayStatics::GetActorOfClass(this, ALTBattleManager::StaticClass()));
	if (BattleManager)
	{
		BattleManager->OnBattleStarted.AddDynamic(this, &ULTOverworldEnemyComponent::HandleBattleStarted);
		BattleManager->OnReturnedToWorld.AddDynamic(this, &ULTOverworldEnemyComponent::HandleReturnedToWorld);
	}

	if (ULTWorldStateSubsystem* WorldState = GetWorld()->GetGameInstance()->GetSubsystem<ULTWorldStateSubsystem>())
	{
		WorldState->OnEnemiesReset.AddDynamic(this, &ULTOverworldEnemyComponent::HandleEnemiesReset);
		if (WorldState->IsDefeated(GetEnemyId()))
		{
			SetDefeated();
		}
	}
}

void ULTOverworldEnemyComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (BattleManager)
	{
		BattleManager->OnBattleStarted.RemoveDynamic(this, &ULTOverworldEnemyComponent::HandleBattleStarted);
		BattleManager->OnReturnedToWorld.RemoveDynamic(this, &ULTOverworldEnemyComponent::HandleReturnedToWorld);
	}
	if (const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (ULTWorldStateSubsystem* WorldState = GameInstance->GetSubsystem<ULTWorldStateSubsystem>())
		{
			WorldState->OnEnemiesReset.RemoveDynamic(this, &ULTOverworldEnemyComponent::HandleEnemiesReset);
		}
	}
	Super::EndPlay(EndPlayReason);
}

AAIController* ULTOverworldEnemyComponent::GetAIController() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn ? Cast<AAIController>(Pawn->GetController()) : nullptr;
}

void ULTOverworldEnemyComponent::SetPresentInWorld(bool bPresent)
{
	AActor* Owner = GetOwner();
	Owner->SetActorHiddenInGame(!bPresent);
	Owner->SetActorEnableCollision(bPresent);
}

void ULTOverworldEnemyComponent::SetDefeated()
{
	bDefeated = true;
	bReturning = false;
	if (ULTWorldStateSubsystem* WorldState = GetWorld()->GetGameInstance()->GetSubsystem<ULTWorldStateSubsystem>())
	{
		WorldState->MarkDefeated(GetEnemyId());
	}
	if (AAIController* Controller = GetAIController())
	{
		Controller->StopMovement();
		if (UBrainComponent* Brain = Controller->GetBrainComponent())
		{
			Brain->StopLogic(TEXT("Defeated"));
		}
	}
	SetPresentInWorld(false);
}

void ULTOverworldEnemyComponent::Revive()
{
	bDefeated = false;
	bReturning = false;
	PatrolIndex = INDEX_NONE;
	GetOwner()->SetActorLocation(HomeLocation, false, nullptr, ETeleportType::TeleportPhysics);
	SetPresentInWorld(true);
	if (AAIController* Controller = GetAIController())
	{
		if (UBlackboardComponent* Blackboard = Controller->GetBlackboardComponent())
		{
			Blackboard->ClearValue(LTEnemyAI::Keys::TargetActor);
			Blackboard->SetValueAsBool(LTEnemyAI::Keys::Returning, false);
		}
		if (UBrainComponent* Brain = Controller->GetBrainComponent())
		{
			// Im Kampf besiegt: Das Brain wurde beim Kampfstart pausiert (HandleBattleStarted) und danach nur gestoppt.
			// Ohne Resume bliebe der neu gestartete Baum pausiert und der Gegner stünde still.
			if (Brain->IsPaused())
			{
				Brain->ResumeLogic(TEXT("Revive"));
			}
			Brain->RestartLogic();
		}
	}
}

void ULTOverworldEnemyComponent::ReturnHome()
{
	bReturning = true;
	if (AAIController* Controller = GetAIController())
	{
		Controller->StopMovement();
		if (UBlackboardComponent* Blackboard = Controller->GetBlackboardComponent())
		{
			Blackboard->ClearValue(LTEnemyAI::Keys::TargetActor);
			Blackboard->SetValueAsBool(LTEnemyAI::Keys::Returning, true);
		}
	}
}

void ULTOverworldEnemyComponent::FinishReturn()
{
	bReturning = false;
	if (AAIController* Controller = GetAIController())
	{
		if (UBlackboardComponent* Blackboard = Controller->GetBlackboardComponent())
		{
			Blackboard->SetValueAsBool(LTEnemyAI::Keys::Returning, false);
		}
	}
}

FVector ULTOverworldEnemyComponent::AdvancePatrol()
{
	PatrolIndex = LTEnemyAI::NextPatrolIndex(PatrolIndex, PatrolPoints.Num());
	if (PatrolIndex == INDEX_NONE || !IsValid(PatrolPoints[PatrolIndex]))
	{
		return HomeLocation;
	}
	return PatrolPoints[PatrolIndex]->GetActorLocation();
}

TArray<FVector> ULTOverworldEnemyComponent::GetLeashAnchors() const
{
	TArray<FVector> Anchors;
	Anchors.Reserve(PatrolPoints.Num() + 1);
	Anchors.Add(HomeLocation);
	for (const AActor* Point : PatrolPoints)
	{
		if (IsValid(Point))
		{
			Anchors.Add(Point->GetActorLocation());
		}
	}
	return Anchors;
}

bool ULTOverworldEnemyComponent::IsEncounterImmune() const
{
	return BattleManager && BattleManager->IsEncounterImmune();
}

void ULTOverworldEnemyComponent::HandleBattleStarted()
{
	bBattlePaused = true;
	if (AAIController* Controller = GetAIController())
	{
		Controller->StopMovement();
		if (UBrainComponent* Brain = Controller->GetBrainComponent())
		{
			Brain->PauseLogic(TEXT("Battle"));
		}
	}
}

void ULTOverworldEnemyComponent::HandleReturnedToWorld()
{
	bBattlePaused = false;
	if (bDefeated)
	{
		return;
	}
	if (AAIController* Controller = GetAIController())
	{
		if (UBrainComponent* Brain = Controller->GetBrainComponent())
		{
			Brain->ResumeLogic(TEXT("Battle"));
		}
	}
}

void ULTOverworldEnemyComponent::HandleEnemiesReset()
{
	if (bDefeated)
	{
		Revive();
	}
}
