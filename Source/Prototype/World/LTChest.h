#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/LTInteractable.h"
#include "LTChest.generated.h"

class APawn;
class UDataTable;
class USceneComponent;
class USphereComponent;
class UStaticMeshComponent;

/** Schatztruhe: feste Beute, einmalig. Geöffnet-Zustand steht im Spielstand (Id = Actor-Name). */
UCLASS()
class PROTOTYPE_API ALTChest : public AActor, public ILTInteractable
{
	GENERATED_BODY()

public:
	ALTChest();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<USphereComponent> InteractRange;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UStaticMeshComponent> Base;

	/** Scharnier an der Rückkante; der Deckel hängt daran und klappt um die Y-Achse. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<USceneComponent> LidHinge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UStaticMeshComponent> Lid;

	/** Item- oder Ausrüstungs-Id → Anzahl. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Chest")
	TMap<FName, int32> Loot;

	/** Für Anzeigenamen im Fund-Text. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UDataTable> ItemTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chest")
	TObjectPtr<UDataTable> EquipmentTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest")
	FText OpenLabel = NSLOCTEXT("LostTower", "ChestPrompt", "E – Öffnen");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest")
	float LidOpenPitch = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest")
	float LidOpenSeconds = 0.4f;

	UFUNCTION(BlueprintPure, Category = "Chest")
	bool IsOpened() const { return bOpened; }

	/** Nach dem Öffnen (Beute ist schon im Inventar). Für Effekte/Sound im Blueprint. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Chest")
	void OnOpened(APawn* Hero);

	/** "Gefunden: Bronzeschwert, Heiltrank ×2" – nach Id sortiert, Anzahl ≤ 0 ausgelassen; leer → "Leer." */
	static FText FormatLoot(const TMap<FName, int32>& Loot, const UDataTable* Items, const UDataTable* Equipment);

	virtual void Interact_Implementation(APawn* Hero) override;
	virtual FText GetInteractText_Implementation() const override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	void SetLidAlpha(float Alpha);

	bool bOpened = false;
	float LidAlpha = 0.0f;
};
