#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LTZoneGate.generated.h"

class UBoxComponent;

namespace LTZoneGate
{
	/** Nur der Spieler, außerhalb eines Kampfs, ohne laufenden Wechsel, nach der Scharf-Verzögerung und mit Ziel. */
	LOSTTOWER_API bool ShouldTravel(bool bIsPlayerPawn, bool bBattleActive, bool bTravelling, bool bArmed, bool bHasTarget);
}

/**
 * Zonen-Tor: Betritt der Held den Trigger, blendet das Bild ab und die Zielmap wird geladen.
 * Ankunft am PlayerStart mit PlayerStartTag == ArrivalTag. Ankunftspunkte außerhalb aller Tor-Trigger platzieren.
 */
UCLASS()
class LOSTTOWER_API ALTZoneGate : public AActor
{
	GENERATED_BODY()

public:
	ALTZoneGate();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Zone")
	TObjectPtr<UBoxComponent> Trigger;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Zone")
	TSoftObjectPtr<UWorld> TargetMap;

	/** PlayerStartTag des Ankunftspunkts in der Zielmap, z. B. "FromBay". */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Zone")
	FName ArrivalTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone", meta = (ClampMin = "0.0"))
	float FadeSeconds = 0.5f;

	/** Nach BeginPlay so lange keine Überlappung auswerten (verhindert Pendeln direkt nach der Ankunft). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone", meta = (ClampMin = "0.0"))
	float ArmDelaySeconds = 1.0f;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void Travel();

	bool IsBattleActive() const;

	TWeakObjectPtr<APawn> TravellingHero;
	double ArmedAtTime = 0.0;
	bool bFading = false;
	FTimerHandle FadeTimer;
};
