#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "UObject/Interface.h"
#include "LTInteractable.generated.h"

class APawn;

UINTERFACE(BlueprintType)
class LOSTTOWER_API ULTInteractable : public UInterface
{
	GENERATED_BODY()
};

/** Etwas in der Welt, das der Held mit der Interaktionstaste benutzen kann (Lagerfeuer, später Truhen). */
class LOSTTOWER_API ILTInteractable
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void Interact(APawn* Hero);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	FText GetInteractText() const;
};

UCLASS()
class LOSTTOWER_API ULTInteractionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Offene Textbox → nächste Seite. Im Kampf → nichts.
	 * Sonst Interaktion mit dem nächsten überlappenden Interactable. false, wenn nichts passiert ist.
	 */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	static bool InteractNearest(APawn* Hero);

	/** Nächstes überlappendes Interactable des Helden oder nullptr. */
	UFUNCTION(BlueprintPure, Category = "Interaction")
	static AActor* FindNearest(APawn* Hero);

	/** Nächstes Interactable aus Kandidaten (2D-Abstand zum Ursprung). */
	static AActor* PickNearest(const FVector& Origin, const TArray<AActor*>& Candidates);
};
