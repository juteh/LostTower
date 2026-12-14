#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LTExplorationHUD.generated.h"

class UTextBlock;
class UWidget;

/** Erkundungs-HUD: Interaktionshinweis und Textbox. Layout in WBP_ExplorationHUD. */
UCLASS(Abstract)
class PROTOTYPE_API ULTExplorationHUD : public UUserWidget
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

private:
	UFUNCTION()
	void HandlePageChanged(FText Text, bool bHasMore);

	UFUNCTION()
	void HandleClosed();

	bool IsBattleActive() const;

	/** Hinweis aus dem nächsten Interactable; per Timer statt NativeTick, damit er auch ohne Zeichnen des Viewports läuft. */
	void UpdateHint();

	FTimerHandle HintTimer;
};
