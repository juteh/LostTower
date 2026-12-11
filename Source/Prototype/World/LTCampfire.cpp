#include "World/LTCampfire.h"
#include "AI/LTDefeatedRegistry.h"
#include "Combat/LTCombatantComponent.h"
#include "Save/LTSave.h"
#include "Components/ArrowComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

ALTCampfire::ALTCampfire()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	InteractRange = CreateDefaultSubobject<USphereComponent>(TEXT("InteractRange"));
	InteractRange->InitSphereRadius(250.0f);
	InteractRange->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	RootComponent = InteractRange;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);

	FireLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FireLight"));
	FireLight->SetupAttachment(RootComponent);
	FireLight->SetRelativeLocation(FVector(0, 0, 60));
	FireLight->SetLightColor(FLinearColor(1.0f, 0.45f, 0.15f));
	FireLight->SetIntensity(5000.0f);
	FireLight->SetAttenuationRadius(800.0f);

	PromptText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("PromptText"));
	PromptText->SetupAttachment(RootComponent);
	PromptText->SetRelativeLocation(FVector(0, 0, 140));
	PromptText->SetHorizontalAlignment(EHTA_Center);
	PromptText->SetWorldSize(28.0f);
	PromptText->SetTextRenderColor(FColor::White);
	PromptText->SetHiddenInGame(true);

	RespawnPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("RespawnPoint"));
	RespawnPoint->SetupAttachment(RootComponent);
	RespawnPoint->SetRelativeLocation(FVector(-200, 0, 100));
}

void ALTCampfire::BeginPlay()
{
	Super::BeginPlay();
	InteractRange->OnComponentBeginOverlap.AddDynamic(this, &ALTCampfire::HandleBeginOverlap);
	InteractRange->OnComponentEndOverlap.AddDynamic(this, &ALTCampfire::HandleEndOverlap);
	PromptText->SetText(PromptLabel);
}

FTransform ALTCampfire::GetRespawnTransform() const
{
	return RespawnPoint->GetComponentTransform();
}

bool ALTCampfire::RestAndSave(APawn* Hero)
{
	if (!Hero)
	{
		return false;
	}
	if (ULTCombatantComponent* Combatant = Hero->FindComponentByClass<ULTCombatantComponent>())
	{
		LTSave::RestStats(Combatant->Stats);
		Combatant->BroadcastStats();
	}
	bool bSaved = false;
	if (ULTWorldStateSubsystem* WorldState = GetGameInstance() ? GetGameInstance()->GetSubsystem<ULTWorldStateSubsystem>() : nullptr)
	{
		WorldState->ResetDefeatedEnemies();
		bSaved = WorldState->SaveAtCampfire(GetFName(), Hero);
	}
	ShowPrompt(true, RestedLabel);
	GetWorldTimerManager().SetTimer(MessageTimer, this, &ALTCampfire::RestorePromptAfterMessage, RestedMessageSeconds, false);
	OnRested(Hero, bSaved);
	return bSaved;
}

void ALTCampfire::Interact_Implementation(APawn* Hero)
{
	RestAndSave(Hero);
}

FText ALTCampfire::GetInteractText_Implementation() const
{
	return PromptLabel;
}

void ALTCampfire::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (Pawn && Pawn->IsPlayerControlled() && !GetWorldTimerManager().IsTimerActive(MessageTimer))
	{
		ShowPrompt(true, PromptLabel);
	}
}

void ALTCampfire::HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (Pawn && Pawn->IsPlayerControlled())
	{
		GetWorldTimerManager().ClearTimer(MessageTimer);
		ShowPrompt(false, PromptLabel);
	}
}

void ALTCampfire::ShowPrompt(bool bVisible, const FText& Text)
{
	PromptText->SetText(Text);
	PromptText->SetHiddenInGame(!bVisible);
	SetActorTickEnabled(bVisible);
}

FRotator ALTCampfire::FacingYaw(const FVector& From, const FVector& To)
{
	const FVector Dir = To - From;
	if (Dir.IsNearlyZero())
	{
		return FRotator::ZeroRotator;
	}
	return FRotator(0.0, Dir.Rotation().Yaw, 0.0);
}

void ALTCampfire::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		PromptText->SetWorldRotation(FacingYaw(PromptText->GetComponentLocation(), Camera->GetCameraLocation()));
	}
}

void ALTCampfire::RestorePromptAfterMessage()
{
	TArray<AActor*> Overlapping;
	InteractRange->GetOverlappingActors(Overlapping, APawn::StaticClass());
	const bool bHeroNear = Overlapping.ContainsByPredicate([](const AActor* A) { return Cast<APawn>(A)->IsPlayerControlled(); });
	ShowPrompt(bHeroNear, PromptLabel);
}
