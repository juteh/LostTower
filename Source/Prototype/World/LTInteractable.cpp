#include "World/LTInteractable.h"
#include "Combat/LTBattleManager.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "UI/LTTextBox.h"

AActor* ULTInteractionLibrary::PickNearest(const FVector& Origin, const TArray<AActor*>& Candidates)
{
	AActor* Best = nullptr;
	double BestDistSq = TNumericLimits<double>::Max();
	for (AActor* Candidate : Candidates)
	{
		if (!IsValid(Candidate) || !Candidate->Implements<ULTInteractable>())
		{
			continue;
		}
		const double DistSq = FVector::DistSquared2D(Origin, Candidate->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Candidate;
		}
	}
	return Best;
}

AActor* ULTInteractionLibrary::FindNearest(APawn* Hero)
{
	if (!Hero)
	{
		return nullptr;
	}
	TArray<AActor*> Overlapping;
	Hero->GetOverlappingActors(Overlapping);
	return PickNearest(Hero->GetActorLocation(), Overlapping);
}

bool ULTInteractionLibrary::InteractNearest(APawn* Hero)
{
	if (!Hero)
	{
		return false;
	}
	UWorld* World = Hero->GetWorld();
	if (ULTTextBoxSubsystem* TextBox = World ? World->GetSubsystem<ULTTextBoxSubsystem>() : nullptr)
	{
		if (TextBox->IsOpen())
		{
			TextBox->Advance();
			return true;
		}
	}
	if (const ALTBattleManager* Manager = Cast<ALTBattleManager>(UGameplayStatics::GetActorOfClass(Hero, ALTBattleManager::StaticClass())))
	{
		if (Manager->GetState() != ELTBattleState::Idle)
		{
			return false;
		}
	}
	AActor* Target = FindNearest(Hero);
	if (!Target)
	{
		return false;
	}
	ILTInteractable::Execute_Interact(Target, Hero);
	return true;
}
