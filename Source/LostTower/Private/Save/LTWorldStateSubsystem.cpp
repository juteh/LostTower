#include "Save/LTWorldStateSubsystem.h"
#include "Combat/LTBattleManager.h"
#include "Combat/LTCombatantComponent.h"
#include "Items/LTEquipmentComponent.h"
#include "Items/LTInventoryComponent.h"
#include "Save/LTSave.h"
#include "World/LTCampfire.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"

DEFINE_LOG_CATEGORY_STATIC(LogLTWorldState, Log, All);

FName LTWorldIds::MakeId(FStringView MapName, FName ActorName)
{
	if (MapName.IsEmpty())
	{
		return ActorName;
	}
	return FName(FString::Printf(TEXT("%.*s.%s"), MapName.Len(), MapName.GetData(), *ActorName.ToString()));
}

FName LTWorldIds::ForActor(const AActor& Actor)
{
	return MakeId(UGameplayStatics::GetCurrentLevelName(&Actor, true), Actor.GetFName());
}

FString LTTravel::MakeOptions(FName ArrivalTag)
{
	return ArrivalTag.IsNone() ? FString() : FString::Printf(TEXT("Portal=%s"), *ArrivalTag.ToString());
}

bool LTTravel::MapPackageExists(const FString& LongPackageName)
{
	// Im PIE zeigt der Soft-Pfad einer schon geladenen Map auf "UEDPIE_<n>_<Map>"; auf der Platte liegt nur "<Map>".
	return FPackageName::DoesPackageExist(UWorld::RemovePIEPrefix(LongPackageName));
}

int32 FLTIdSet::Reset()
{
	const int32 Count = Ids.Num();
	Ids.Reset();
	return Count;
}

void ULTWorldStateSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	PostWorldInitHandle = FWorldDelegates::OnPostWorldInitialization.AddUObject(this, &ULTWorldStateSubsystem::HandlePostWorldInit);
}

void ULTWorldStateSubsystem::Deinitialize()
{
	FWorldDelegates::OnPostWorldInitialization.Remove(PostWorldInitHandle);
	Super::Deinitialize();
}

void ULTWorldStateSubsystem::MarkDefeated(FName EnemyId)
{
	DefeatedEnemies.Mark(EnemyId);
}

bool ULTWorldStateSubsystem::IsDefeated(FName EnemyId) const
{
	return DefeatedEnemies.Contains(EnemyId);
}

int32 ULTWorldStateSubsystem::ResetDefeatedEnemies()
{
	const int32 Count = DefeatedEnemies.Reset();
	OnEnemiesReset.Broadcast();
	return Count;
}

bool ULTWorldStateSubsystem::SaveAtCampfire(FName CampfireId, APawn* Hero)
{
	const ULTCombatantComponent* Combatant = Hero ? Hero->FindComponentByClass<ULTCombatantComponent>() : nullptr;
	const ULTInventoryComponent* Inventory = Hero ? Hero->FindComponentByClass<ULTInventoryComponent>() : nullptr;
	if (!Combatant || !Inventory)
	{
		UE_LOG(LogLTWorldState, Warning, TEXT("SaveAtCampfire: hero without combatant or inventory."));
		return false;
	}
	ULTSaveGame* Save = Cast<ULTSaveGame>(UGameplayStatics::CreateSaveGameObject(ULTSaveGame::StaticClass()));
	LTSave::CaptureHero(*Combatant, *Inventory, Hero->FindComponentByClass<ULTEquipmentComponent>(), Save->Hero);
	Save->MapName = FName(UGameplayStatics::GetCurrentLevelName(Hero));
	Save->CampfireId = CampfireId;
	Save->DefeatedEnemies = DefeatedEnemies.ToArray();
	Save->OpenedChests = OpenedChests.ToArray();
	return UGameplayStatics::SaveGameToSlot(Save, LTSave::SlotName, LTSave::UserIndex);
}

bool ULTWorldStateSubsystem::HasSave() const
{
	return UGameplayStatics::DoesSaveGameExist(LTSave::SlotName, LTSave::UserIndex);
}

void ULTWorldStateSubsystem::RestartFromLastSave(const UObject* WorldContext)
{
	ULTSaveGame* Save = HasSave()
		? Cast<ULTSaveGame>(UGameplayStatics::LoadGameFromSlot(LTSave::SlotName, LTSave::UserIndex))
		: nullptr;
	if (!Save)
	{
		// Kein Spielstand: Level startet frisch, also auch Gegner und Truhen frisch.
		DefeatedEnemies.Reset();
		OpenedChests.Reset();
		UGameplayStatics::OpenLevel(WorldContext, FName(UGameplayStatics::GetCurrentLevelName(WorldContext)));
		return;
	}
	DefeatedEnemies.SetFrom(Save->DefeatedEnemies);
	OpenedChests.SetFrom(Save->OpenedChests);
	PendingRestore = Save;
	UGameplayStatics::OpenLevel(WorldContext, Save->MapName);
}

void ULTWorldStateSubsystem::HandlePostWorldInit(UWorld* World, const UWorld::InitializationValues IVS)
{
	if (World && World->IsGameWorld() && World->GetGameInstance() == GetGameInstance())
	{
		World->OnWorldBeginPlay.AddUObject(this, &ULTWorldStateSubsystem::HandleWorldBeginPlay, TWeakObjectPtr<UWorld>(World));
	}
}

bool ULTWorldStateSubsystem::TravelToZone(APawn* Hero, TSoftObjectPtr<UWorld> TargetMap, FName ArrivalTag)
{
	const ULTCombatantComponent* Combatant = Hero ? Hero->FindComponentByClass<ULTCombatantComponent>() : nullptr;
	const ULTInventoryComponent* Inventory = Hero ? Hero->FindComponentByClass<ULTInventoryComponent>() : nullptr;
	if (!Combatant || !Inventory || TargetMap.IsNull())
	{
		UE_LOG(LogLTWorldState, Warning, TEXT("TravelToZone: hero components or target map missing."));
		return false;
	}
	const FString PackageName = TargetMap.ToSoftObjectPath().GetLongPackageName();
	if (!LTTravel::MapPackageExists(PackageName))
	{
		// Veralteter Pfad (Map umbenannt/verschoben): sonst bliebe IsTravelling() hängen und alle Tore gesperrt.
		UE_LOG(LogLTWorldState, Error, TEXT("TravelToZone: target map %s does not exist."), *PackageName);
		return false;
	}
	FLTHeroSave HeroSave;
	LTSave::CaptureHero(*Combatant, *Inventory, Hero->FindComponentByClass<ULTEquipmentComponent>(), HeroSave);
	PendingTravel = MoveTemp(HeroSave);
	UGameplayStatics::OpenLevelBySoftObjectPtr(Hero, TargetMap, true, LTTravel::MakeOptions(ArrivalTag));
	return true;
}

void ULTWorldStateSubsystem::HandleWorldBeginPlay(TWeakObjectPtr<UWorld> World)
{
	if (!World.IsValid())
	{
		return;
	}
	if (PendingRestore)
	{
		// Laden hat Vorrang vor einem gleichzeitig angefangenen Zonenwechsel.
		PendingTravel.Reset();
		RestoreHero(*World);
	}
	else if (PendingTravel.IsSet())
	{
		const FLTHeroSave HeroSave = PendingTravel.GetValue();
		PendingTravel.Reset();
		ApplyHeroSave(*World, HeroSave);
	}
}

bool ULTWorldStateSubsystem::ApplyHeroSave(UWorld& World, const FLTHeroSave& HeroSave)
{
	APawn* Hero = UGameplayStatics::GetPlayerPawn(&World, 0);
	ULTCombatantComponent* Combatant = Hero ? Hero->FindComponentByClass<ULTCombatantComponent>() : nullptr;
	ULTInventoryComponent* Inventory = Hero ? Hero->FindComponentByClass<ULTInventoryComponent>() : nullptr;
	const ALTBattleManager* Manager = Cast<ALTBattleManager>(UGameplayStatics::GetActorOfClass(&World, ALTBattleManager::StaticClass()));
	if (!Combatant || !Inventory || !Manager || !Manager->HeroGrowth)
	{
		UE_LOG(LogLTWorldState, Warning, TEXT("ApplyHeroSave: hero components or HeroGrowth missing, hero state not applied."));
		return false;
	}
	LTSave::ApplyHero(HeroSave, *Combatant, *Inventory, Hero->FindComponentByClass<ULTEquipmentComponent>(), *Manager->HeroGrowth);
	return true;
}

void ULTWorldStateSubsystem::RestoreHero(UWorld& World)
{
	ULTSaveGame* Save = PendingRestore;
	PendingRestore = nullptr;

	if (!ApplyHeroSave(World, Save->Hero))
	{
		return;
	}
	APawn* Hero = UGameplayStatics::GetPlayerPawn(&World, 0);

	for (TActorIterator<ALTCampfire> It(&World); It; ++It)
	{
		if (LTWorldIds::ForActor(**It) == Save->CampfireId)
		{
			Hero->TeleportTo(It->GetRespawnTransform().GetLocation(), It->GetRespawnTransform().Rotator());
			if (AController* Controller = Hero->GetController())
			{
				Controller->SetControlRotation(It->GetRespawnTransform().Rotator());
			}
			break;
		}
	}
}
