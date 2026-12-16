#include "AI/BTService_LTCheckGiveUp.h"
#include "AI/LTEnemyAI.h"
#include "AI/LTOverworldEnemyComponent.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Pawn.h"

UBTService_LTCheckGiveUp::UBTService_LTCheckGiveUp()
{
	NodeName = TEXT("LT Check Give Up");
	Interval = 0.3f;
	RandomDeviation = 0.05f;
}

void UBTService_LTCheckGiveUp::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	const AAIController* Controller = OwnerComp.GetAIOwner();
	const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	ULTOverworldEnemyComponent* Enemy = Pawn ? Pawn->FindComponentByClass<ULTOverworldEnemyComponent>() : nullptr;
	const UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	const AActor* Target = BB ? Cast<AActor>(BB->GetValueAsObject(LTEnemyAI::Keys::TargetActor)) : nullptr;
	if (!Enemy || !Target)
	{
		return;
	}
	if (LTEnemyAI::ShouldGiveUp(Enemy->GetLeashAnchors(),Pawn->GetActorLocation(), Target->GetActorLocation(), Enemy->LeashDistance, Enemy->LoseDistance))
	{
		Enemy->ReturnHome();
	}
}
