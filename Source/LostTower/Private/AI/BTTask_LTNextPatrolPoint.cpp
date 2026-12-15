#include "AI/BTTask_LTNextPatrolPoint.h"
#include "AI/LTEnemyAI.h"
#include "AI/LTOverworldEnemyComponent.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Pawn.h"

UBTTask_LTNextPatrolPoint::UBTTask_LTNextPatrolPoint()
{
	NodeName = TEXT("LT Next Patrol Point");
}

EBTNodeResult::Type UBTTask_LTNextPatrolPoint::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	const AAIController* Controller = OwnerComp.GetAIOwner();
	const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	ULTOverworldEnemyComponent* Enemy = Pawn ? Pawn->FindComponentByClass<ULTOverworldEnemyComponent>() : nullptr;
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	if (!Enemy || !BB)
	{
		return EBTNodeResult::Failed;
	}
	BB->SetValueAsVector(LTEnemyAI::Keys::PatrolLocation, Enemy->AdvancePatrol());
	return EBTNodeResult::Succeeded;
}
