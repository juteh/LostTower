#include "UI/LTExplorationHUD.h"
#include "Combat/LTBattleManager.h"
#include "UI/LTTextBox.h"
#include "World/LTInteractable.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

void ULTExplorationHUD::NativeConstruct()
{
	Super::NativeConstruct();
	TextBoxPanel->SetVisibility(ESlateVisibility::Collapsed);
	HintPanel->SetVisibility(ESlateVisibility::Collapsed);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(HintTimer, FTimerDelegate::CreateUObject(this, &ULTExplorationHUD::UpdateHint), 0.1f, true);
	}
	if (ULTTextBoxSubsystem* TextBox = GetWorld() ? GetWorld()->GetSubsystem<ULTTextBoxSubsystem>() : nullptr)
	{
		TextBox->OnPageChanged.AddUniqueDynamic(this, &ULTExplorationHUD::HandlePageChanged);
		TextBox->OnClosed.AddUniqueDynamic(this, &ULTExplorationHUD::HandleClosed);
		if (TextBox->IsOpen())
		{
			HandlePageChanged(TextBox->GetCurrentPage(), TextBox->HasMorePages());
		}
	}
}

void ULTExplorationHUD::NativeDestruct()
{
	if (ULTTextBoxSubsystem* TextBox = GetWorld() ? GetWorld()->GetSubsystem<ULTTextBoxSubsystem>() : nullptr)
	{
		TextBox->OnPageChanged.RemoveAll(this);
		TextBox->OnClosed.RemoveAll(this);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HintTimer);
	}
	Super::NativeDestruct();
}

void ULTExplorationHUD::UpdateHint()
{
	FText Hint;
	const ULTTextBoxSubsystem* TextBox = GetWorld() ? GetWorld()->GetSubsystem<ULTTextBoxSubsystem>() : nullptr;
	const bool bTextOpen = TextBox && TextBox->IsOpen();
	if (!bTextOpen && !IsBattleActive())
	{
		if (AActor* Target = ULTInteractionLibrary::FindNearest(GetOwningPlayerPawn()))
		{
			Hint = ILTInteractable::Execute_GetInteractText(Target);
		}
	}
	HintText->SetText(Hint);
	HintPanel->SetVisibility(Hint.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}

void ULTExplorationHUD::HandlePageChanged(FText Text, bool bHasMore)
{
	TextBoxBody->SetText(Text);
	TextBoxPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (MoreIndicator)
	{
		MoreIndicator->SetVisibility(bHasMore ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
}

void ULTExplorationHUD::HandleClosed()
{
	TextBoxPanel->SetVisibility(ESlateVisibility::Collapsed);
}

bool ULTExplorationHUD::IsBattleActive() const
{
	const ALTBattleManager* Manager = Cast<ALTBattleManager>(UGameplayStatics::GetActorOfClass(this, ALTBattleManager::StaticClass()));
	return Manager && Manager->GetState() != ELTBattleState::Idle;
}
