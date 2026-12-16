#include "World/LTCampfire.h"
#include "Save/LTWorldStateSubsystem.h"
#include "Combat/LTCombatantComponent.h"
#include "Save/LTSave.h"
#include "Components/ArrowComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "UI/LTTextBox.h"

ALTCampfire::ALTCampfire()
{
	PrimaryActorTick.bCanEverTick = false;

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

	RespawnPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("RespawnPoint"));
	RespawnPoint->SetupAttachment(RootComponent);
	RespawnPoint->SetRelativeLocation(FVector(-200, 0, 100));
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
		bSaved = WorldState->SaveAtCampfire(LTWorldIds::ForActor(*this), Hero);
	}
	if (ULTTextBoxSubsystem* TextBox = GetWorld()->GetSubsystem<ULTTextBoxSubsystem>())
	{
		TextBox->ShowPages({ RestedLabel }, Hero);
	}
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
