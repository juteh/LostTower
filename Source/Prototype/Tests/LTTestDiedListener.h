#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "LTTestDiedListener.generated.h"

/** Nur für Automation Tests: zählt OnDied-Broadcasts. */
UCLASS(Transient, NotBlueprintable)
class ULTTestDiedListener : public UObject
{
	GENERATED_BODY()

public:
	int32 Count = 0;

	UFUNCTION()
	void HandleDied() { ++Count; }
};
