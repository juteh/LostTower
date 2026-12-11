#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_LTFinishReturn.generated.h"

/** Beendet die Heimkehr: bReturning im Blackboard und in der Gegner-Komponente auf false. */
UCLASS(meta = (DisplayName = "LT Finish Return"))
class PROTOTYPE_API UBTTask_LTFinishReturn : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTask_LTFinishReturn();

protected:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
