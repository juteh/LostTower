#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LTBattleArena.generated.h"

class UCameraComponent;

/** Kampfplatz mit Positionen für Held und bis zu drei Gegner sowie Kampfkamera. */
UCLASS()
class PROTOTYPE_API ALTBattleArena : public AActor
{
	GENERATED_BODY()

public:
	ALTBattleArena();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<USceneComponent> HeroSpot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<USceneComponent> EnemySpot0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<USceneComponent> EnemySpot1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<USceneComponent> EnemySpot2;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<UCameraComponent> BattleCamera;

	UPROPERTY(BlueprintReadOnly, Category = "Arena")
	TArray<TObjectPtr<USceneComponent>> EnemySpots;
};
