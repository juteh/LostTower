#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LTExplorationHUD.generated.h"

class UTextBlock;
class UWidget;

/** Erkundungs-HUD: Interaktionshinweis und Textbox. Layout in WBP_ExplorationHUD. */
UCLASS(Abstract)
class LOSTTOWER_API ULTExplorationHUD : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> HintPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> HintText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> TextBoxPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TextBoxBody;

	/** "▸" – sichtbar, wenn weitere Seiten folgen. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> MoreIndicator;

	/** Zonenname bei Ankunft (aus ALTZoneInfo der Map); ohne ZoneInfo bleibt er verborgen. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ZoneNamePanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ZoneNameText;

	UPROPERTY(EditDefaultsOnly, Category = "Zone", meta = (ClampMin = "0.0"))
	float ZoneNameSeconds = 3.0f;

private:
	UFUNCTION()
	void HandlePageChanged(FText Text, bool bHasMore);

	UFUNCTION()
	void HandleClosed();

	bool IsBattleActive() const;

	/** Hinweis aus dem nächsten Interactable; per Timer statt NativeTick, damit er auch ohne Zeichnen des Viewports läuft. */
	void UpdateHint();

	FTimerHandle HintTimer;

	/** Zonenname aus ALTZoneInfo für ZoneNameSeconds einblenden. */
	void ShowZoneName();

	FTimerHandle ZoneNameTimer;
};
