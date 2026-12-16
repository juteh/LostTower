#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "LTZoneInfo.generated.h"

/** Einmal pro Zonen-Map: Name der Zone (Einblendung bei Ankunft), später auch Ambience/Musik. */
UCLASS()
class LOSTTOWER_API ALTZoneInfo : public AInfo
{
	GENERATED_BODY()

public:
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Zone")
	FText ZoneName;
};
