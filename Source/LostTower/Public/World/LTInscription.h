#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/LTInteractable.h"
#include "LTInscription.generated.h"

class APawn;
class USphereComponent;
class UStaticMeshComponent;

/** Inschrift / Stein: zeigt Textseiten in der Textbox. */
UCLASS()
class LOSTTOWER_API ALTInscription : public AActor, public ILTInteractable
{
	GENERATED_BODY()

public:
	ALTInscription();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inscription")
	TObjectPtr<USphereComponent> InteractRange;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inscription")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Eine Seite pro Eintrag; E blättert weiter. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Inscription", meta = (MultiLine = true))
	TArray<FText> Pages;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inscription")
	FText ReadLabel = NSLOCTEXT("LostTower", "InscriptionPrompt", "E – Lesen");

	virtual void Interact_Implementation(APawn* Hero) override;
	virtual FText GetInteractText_Implementation() const override;
};
