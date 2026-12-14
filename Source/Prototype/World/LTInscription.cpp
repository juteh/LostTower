#include "World/LTInscription.h"
#include "UI/LTTextBox.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

ALTInscription::ALTInscription()
{
	PrimaryActorTick.bCanEverTick = false;

	InteractRange = CreateDefaultSubobject<USphereComponent>(TEXT("InteractRange"));
	InteractRange->InitSphereRadius(200.0f);
	InteractRange->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	RootComponent = InteractRange;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
}

void ALTInscription::Interact_Implementation(APawn* Hero)
{
	if (ULTTextBoxSubsystem* TextBox = GetWorld()->GetSubsystem<ULTTextBoxSubsystem>())
	{
		TextBox->ShowPages(Pages, Hero);
	}
}

FText ALTInscription::GetInteractText_Implementation() const
{
	return Pages.Num() > 0 ? ReadLabel : FText::GetEmpty();
}
