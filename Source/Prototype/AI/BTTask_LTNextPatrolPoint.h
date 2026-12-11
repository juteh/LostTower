#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_LTNextPatrolPoint.generated.h"

/** Schaltet die Patrouille des Overworld-Gegners weiter und schreibt den Wegpunkt nach PatrolLocation. */
UCLASS(meta = (DisplayName = "LT Next Patrol Point"))
class PROTOTYPE_API UBTTask_LTNextPatrolPoint : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTask_LTNextPatrolPoint();

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
