#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BTService_LTCheckGiveUp.generated.h"

/** Prüft während der Verfolgung LTEnemyAI::ShouldGiveUp; bei true kehrt der Gegner heim. */
UCLASS(meta = (DisplayName = "LT Check Give Up"))
class PROTOTYPE_API UBTService_LTCheckGiveUp : public UBTService
{
	GENERATED_BODY()

public:
	UBTService_LTCheckGiveUp();

protected:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};
