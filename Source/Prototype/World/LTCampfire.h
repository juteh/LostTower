#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/LTInteractable.h"
#include "LTCampfire.generated.h"

class APawn;
class UArrowComponent;
class UPointLightComponent;
class USphereComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/** Lagerfeuer: Rasten heilt, setzt besiegte Gegner zurück und speichert. Niederlage startet hier neu. */
UCLASS()
class PROTOTYPE_API ALTCampfire : public AActor, public ILTInteractable
{
	GENERATED_BODY()

public:
	ALTCampfire();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campfire")
	TObjectPtr<USphereComponent> InteractRange;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campfire")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campfire")
	TObjectPtr<UPointLightComponent> FireLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campfire")
	TObjectPtr<UTextRenderComponent> PromptText;

	/** Hier steht der Held nach einer Niederlage (Pfeil zeigt die Blickrichtung). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Campfire")
	TObjectPtr<UArrowComponent> RespawnPoint;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Campfire")
	FText PromptLabel = NSLOCTEXT("LostTower", "CampfirePrompt", "E – Rasten");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Campfire")
	FText RestedLabel = NSLOCTEXT("LostTower", "CampfireRested", "Ausgeruht – gespeichert");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Campfire")
	float RestedMessageSeconds = 2.0f;

	/** Nach dem Rasten (Heilung, Reset, Speichern). bSaved = Slot geschrieben. Für Effekte/Sound im Blueprint. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Campfire")
	void OnRested(APawn* Hero, bool bSaved);

	/** HP/MP voll, besiegte Gegner zurück, speichern. Liefert true, wenn gespeichert wurde. */
	UFUNCTION(BlueprintCallable, Category = "Campfire")
	bool RestAndSave(APawn* Hero);

	UFUNCTION(BlueprintPure, Category = "Campfire")
	FTransform GetRespawnTransform() const;

	virtual void Interact_Implementation(APawn* Hero) override;
	virtual FText GetInteractText_Implementation() const override;

	/** Nur Gier-Drehung, mit der ein TextRender (Vorderseite +X) von From aus zu To blickt. */
	static FRotator FacingYaw(const FVector& From, const FVector& To);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	void ShowPrompt(bool bVisible, const FText& Text);
	void RestorePromptAfterMessage();

	FTimerHandle MessageTimer;
};
