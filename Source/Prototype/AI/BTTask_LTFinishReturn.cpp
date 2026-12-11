#include "AI/BTTask_LTFinishReturn.h"
#include "AI/LTEnemyAI.h"
#include "AI/LTOverworldEnemyComponent.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Pawn.h"

UBTTask_LTFinishReturn::UBTTask_LTFinishReturn()
{
	NodeName = TEXT("LT Finish Return");
}

EBTNodeResult::Type UBTTask_LTFinishReturn::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	const AAIController* Controller = OwnerComp.GetAIOwner();
	const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	if (ULTOverworldEnemyComponent* Enemy = Pawn ? Pawn->FindComponentByClass<ULTOverworldEnemyComponent>() : nullptr)
	{
		Enemy->FinishReturn();
	}
	if (UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent())
	{
		BB->SetValueAsBool(LTEnemyAI::Keys::Returning, false);
	}
	return EBTNodeResult::Succeeded;
}
