#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "LTTextBox.generated.h"

class APawn;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLTOnTextPage, FText, Text, bool, bHasMore);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLTOnTextClosed);

/** Blättert durch Textseiten (Inschriften, Fundmeldungen). Reine Logik. */
struct LOSTTOWER_API FLTTextPager
{
	/** Leere Liste öffnet nichts. */
	void Open(const TArray<FText>& InPages);

	/** Nächste Seite. true, solange danach noch eine Seite offen ist. */
	bool Advance();

	/** Sofort schließen, egal auf welcher Seite. */
	void Close() { Pages.Reset(); Index = INDEX_NONE; }

	bool IsOpen() const { return Pages.IsValidIndex(Index); }
	FText Current() const { return IsOpen() ? Pages[Index] : FText::GetEmpty(); }
	bool HasMore() const { return Pages.IsValidIndex(Index + 1); }

private:
	TArray<FText> Pages;
	int32 Index = INDEX_NONE;
};

/** Textbox der Erkundung: hält die Seiten und sperrt die Bewegung, solange sie offen ist. */
UCLASS()
class LOSTTOWER_API ULTTextBoxSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "TextBox")
	void ShowPages(const TArray<FText>& Pages, APawn* Hero);

	UFUNCTION(BlueprintCallable, Category = "TextBox")
	void Advance();

	/** Schließt die Textbox sofort (z. B. wenn ein Kampf beginnt). */
	void Close();

	UFUNCTION(BlueprintPure, Category = "TextBox")
	bool IsOpen() const { return Pager.IsOpen(); }

	UFUNCTION(BlueprintPure, Category = "TextBox")
	FText GetCurrentPage() const { return Pager.Current(); }

	UFUNCTION(BlueprintPure, Category = "TextBox")
	bool HasMorePages() const { return Pager.HasMore(); }

	UPROPERTY(BlueprintAssignable, Category = "TextBox")
	FLTOnTextPage OnPageChanged;

	UPROPERTY(BlueprintAssignable, Category = "TextBox")
	FLTOnTextClosed OnClosed;

private:
	void SetMoveBlocked(bool bBlocked);

	FLTTextPager Pager;
	TWeakObjectPtr<APawn> Reader;
};
