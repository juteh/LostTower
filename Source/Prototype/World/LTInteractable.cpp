#include "World/LTInteractable.h"
#include "GameFramework/Pawn.h"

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

bool ULTInteractionLibrary::InteractNearest(APawn* Hero)
{
	if (!Hero)
	{
		return false;
	}
	TArray<AActor*> Overlapping;
	Hero->GetOverlappingActors(Overlapping);
	AActor* Target = PickNearest(Hero->GetActorLocation(), Overlapping);
	if (!Target)
	{
		return false;
	}
	ILTInteractable::Execute_Interact(Target, Hero);
	return true;
}
