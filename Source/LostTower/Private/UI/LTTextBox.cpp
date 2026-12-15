#include "UI/LTTextBox.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

void FLTTextPager::Open(const TArray<FText>& InPages)
{
	Pages = InPages;
	Index = Pages.Num() > 0 ? 0 : INDEX_NONE;
}

bool FLTTextPager::Advance()
{
	if (!IsOpen())
	{
		return false;
	}
	++Index;
	if (!IsOpen())
	{
		Pages.Reset();
		Index = INDEX_NONE;
		return false;
	}
	return true;
}

void ULTTextBoxSubsystem::ShowPages(const TArray<FText>& Pages, APawn* Hero)
{
	if (Pages.Num() == 0)
	{
		return;
	}
	if (Pager.IsOpen())
	{
		SetMoveBlocked(false);
	}
	Pager.Open(Pages);
	Reader = Hero;
	SetMoveBlocked(true);
	OnPageChanged.Broadcast(Pager.Current(), Pager.HasMore());
}

void ULTTextBoxSubsystem::Advance()
{
	if (!Pager.IsOpen())
	{
		return;
	}
	if (Pager.Advance())
	{
		OnPageChanged.Broadcast(Pager.Current(), Pager.HasMore());
		return;
	}
	SetMoveBlocked(false);
	Reader.Reset();
	OnClosed.Broadcast();
}

void ULTTextBoxSubsystem::SetMoveBlocked(bool bBlocked)
{
	if (AController* Controller = Reader.IsValid() ? Reader->GetController() : nullptr)
	{
		Controller->SetIgnoreMoveInput(bBlocked);
	}
}

void ULTTextBoxSubsystem::Close()
{
	if (!Pager.IsOpen())
	{
		return;
	}
	Pager.Close();
	SetMoveBlocked(false);
	Reader.Reset();
	OnClosed.Broadcast();
}
