#include "World/LTZoneGate.h"
#include "Combat/LTBattleManager.h"
#include "Save/LTWorldStateSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

bool LTZoneGate::ShouldTravel(bool bIsPlayerPawn, bool bBattleActive, bool bTravelling, bool bArmed, bool bHasTarget)
{
	return bIsPlayerPawn && !bBattleActive && !bTravelling && bArmed && bHasTarget;
}

ALTZoneGate::ALTZoneGate()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->InitBoxExtent(FVector(150.0f, 300.0f, 200.0f));
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	Trigger->ShapeColor = FColor(255, 160, 0);
	RootComponent = Trigger;
}

void ALTZoneGate::BeginPlay()
{
	Super::BeginPlay();
	ArmedAtTime = GetWorld()->GetTimeSeconds() + ArmDelaySeconds;
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ALTZoneGate::HandleBeginOverlap);
}

void ALTZoneGate::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	APawn* Pawn = Cast<APawn>(OtherActor);
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	const UGameInstance* GameInstance = GetGameInstance();
	const ULTWorldStateSubsystem* WorldState = GameInstance ? GameInstance->GetSubsystem<ULTWorldStateSubsystem>() : nullptr;
	const bool bTravelling = bFading || (WorldState && WorldState->IsTravelling());
	const bool bArmed = GetWorld()->GetTimeSeconds() >= ArmedAtTime;

	if (!LTZoneGate::ShouldTravel(PC != nullptr, IsBattleActive(), bTravelling, bArmed, !TargetMap.IsNull()))
	{
		return;
	}
	bFading = true;
	TravellingHero = Pawn;
	Pawn->DisableInput(PC);
	if (PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->StartCameraFade(0.0f, 1.0f, FadeSeconds, FLinearColor::Black, false, true);
	}
	if (FadeSeconds > 0.0f)
	{
		GetWorldTimerManager().SetTimer(FadeTimer, this, &ALTZoneGate::Travel, FadeSeconds, false);
	}
	else
	{
		Travel();
	}
}

void ALTZoneGate::Travel()
{
	APawn* Hero = TravellingHero.Get();
	UGameInstance* GameInstance = GetGameInstance();
	ULTWorldStateSubsystem* WorldState = GameInstance ? GameInstance->GetSubsystem<ULTWorldStateSubsystem>() : nullptr;
	// Kampf kann während der Abblende begonnen haben (Gegner holt den Helden am Tor ein) – dann nicht reisen.
	if (!Hero || !WorldState || IsBattleActive() || !WorldState->TravelToZone(Hero, TargetMap, ArrivalTag))
	{
		// Wechsel nicht möglich: Bild und Eingabe zurückgeben, damit das Spiel nicht schwarz hängen bleibt.
		bFading = false;
		if (APlayerController* PC = Hero ? Cast<APlayerController>(Hero->GetController()) : nullptr)
		{
			Hero->EnableInput(PC);
			if (PC->PlayerCameraManager)
			{
				PC->PlayerCameraManager->StopCameraFade();
			}
		}
	}
}

bool ALTZoneGate::IsBattleActive() const
{
	const ALTBattleManager* Manager = Cast<ALTBattleManager>(UGameplayStatics::GetActorOfClass(this, ALTBattleManager::StaticClass()));
	return Manager && Manager->GetState() != ELTBattleState::Idle;
}
