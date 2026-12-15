#include "AI/LTOverworldAIController.h"
#include "AI/LTEnemyAI.h"
#include "AI/LTOverworldEnemyComponent.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Pawn.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"

ALTOverworldAIController::ALTOverworldAIController()
{
	Perception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("Perception"));
	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = 1200.0f;
	SightConfig->LoseSightRadius = 1500.0f;
	SightConfig->PeripheralVisionAngleDegrees = 70.0f;
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;
	Perception->ConfigureSense(*SightConfig);
	Perception->SetDominantSense(SightConfig->GetSenseImplementation());
	SetPerceptionComponent(*Perception);
}

void ALTOverworldAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	const ULTOverworldEnemyComponent* Enemy = InPawn ? InPawn->FindComponentByClass<ULTOverworldEnemyComponent>() : nullptr;
	if (Enemy)
	{
		SightConfig->SightRadius = Enemy->SightRadius;
		SightConfig->LoseSightRadius = FMath::Max(Enemy->LoseSightRadius, Enemy->SightRadius);
		Perception->ConfigureSense(*SightConfig);
	}
	Perception->OnTargetPerceptionUpdated.AddUniqueDynamic(this, &ALTOverworldAIController::HandleTargetPerceptionUpdated);

	if (BehaviorTree && RunBehaviorTree(BehaviorTree))
	{
		if (UBlackboardComponent* BB = GetBlackboardComponent())
		{
			BB->SetValueAsVector(LTEnemyAI::Keys::HomeLocation, InPawn->GetActorLocation());
			BB->SetValueAsVector(LTEnemyAI::Keys::PatrolLocation, InPawn->GetActorLocation());
		}
	}
}

void ALTOverworldAIController::HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	const APawn* SeenPawn = Cast<APawn>(Actor);
	if (!SeenPawn || !SeenPawn->IsPlayerControlled() || !Stimulus.WasSuccessfullySensed())
	{
		// Sicht verloren: der Service CheckGiveUp entscheidet über das Aufgeben.
		return;
	}
	const ULTOverworldEnemyComponent* Enemy = GetPawn() ? GetPawn()->FindComponentByClass<ULTOverworldEnemyComponent>() : nullptr;
	if (Enemy && LTEnemyAI::ShouldIgnoreSighting(Enemy->bReturning, Enemy->bDefeated, Enemy->bBattlePaused, Enemy->IsEncounterImmune()))
	{
		return;
	}
	if (UBlackboardComponent* BB = GetBlackboardComponent())
	{
		BB->SetValueAsObject(LTEnemyAI::Keys::TargetActor, Actor);
	}
}
