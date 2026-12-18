#include "Combat/LTBattleManager.h"
#include "Save/LTWorldStateSubsystem.h"
#include "AI/LTOverworldEnemyComponent.h"
#include "Combat/LTBattleArena.h"
#include "Combat/LTCombatantComponent.h"
#include "Combat/LTCombatMath.h"
#include "Combat/LTLeveling.h"
#include "Combat/LTItems.h"
#include "Combat/LTTechniques.h"
#include "Items/LTEquipmentComponent.h"
#include "Items/LTInventoryComponent.h"
#include "UI/LTMenuLibrary.h"
#include "UI/LTTextBox.h"
#include "Blueprint/UserWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/MeshComponent.h"
#include "Engine/CurveTable.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogLTBattle, Log, All);

namespace
{
	constexpr int32 HeroId = 0;
	const FName GrayboxColorParameter(TEXT("Color"));

	/** bStandOnPoint: Location ist ein Bodenpunkt; der Pawn wird um seine halbe Kollisionshöhe angehoben. */
	void TeleportPawn(APawn* Pawn, const FVector& Location, const FRotator& Rotation, bool bStandOnPoint)
	{
		if (UPawnMovementComponent* Movement = Pawn->GetMovementComponent())
		{
			Movement->StopMovementImmediately();
		}
		const FVector Target = bStandOnPoint
			? Location + FVector(0.0, 0.0, Pawn->GetSimpleCollisionHalfHeight())
			: Location;
		Pawn->SetActorLocationAndRotation(Target, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
		if (AController* Controller = Pawn->GetController())
		{
			Controller->SetControlRotation(Rotation);
		}
	}
}

ALTBattleManager::ALTBattleManager()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

bool ALTBattleManager::StartBattle(APawn* Hero, const TArray<FName>& EnemyRows, ALTBattleArena* Arena, AActor* OverworldEnemy)
{
	if (State != ELTBattleState::Idle || IsEncounterImmune())
	{
		return false;
	}
	if (!Hero || !Arena || !EnemyTable || !BattleEnemyClass)
	{
		UE_LOG(LogLTBattle, Warning, TEXT("StartBattle: Hero, Arena, EnemyTable or BattleEnemyClass missing."));
		return false;
	}

	ULTCombatantComponent* HeroCombatant = Hero->FindComponentByClass<ULTCombatantComponent>();
	if (!HeroCombatant)
	{
		UE_LOG(LogLTBattle, Warning, TEXT("StartBattle: %s has no LTCombatantComponent."), *Hero->GetName());
		return false;
	}

	HeroPawn = Hero;
	CurrentArena = Arena;
	CurrentOverworldEnemy = OverworldEnemy;
	SavedHeroTransform = Hero->GetActorTransform();

	Combatants.Reset();
	SpawnedEnemies.Reset();
	bFleeBlocked = false;
	HeroCombatant->Team = ELTTeam::Hero;
	HeroCombatant->bDefending = false;
	Combatants.Add(HeroCombatant);

	// Gegner an den Arena-Positionen spawnen.
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const int32 EnemyCount = FMath::Min(EnemyRows.Num(), Arena->EnemySpots.Num());
	if (EnemyRows.Num() > EnemyCount)
	{
		UE_LOG(LogLTBattle, Warning, TEXT("StartBattle: %d enemies requested, but arena %s has only %d spots; extra enemies are skipped."),
			EnemyRows.Num(), *Arena->GetName(), Arena->EnemySpots.Num());
	}
	for (int32 i = 0; i < EnemyCount; ++i)
	{
		const FLTEnemyRow* Row = EnemyTable->FindRow<FLTEnemyRow>(EnemyRows[i], TEXT("StartBattle"));
		USceneComponent* Spot = Arena->EnemySpots[i];
		if (!Row || !Spot)
		{
			continue;
		}

		AActor* Enemy = GetWorld()->SpawnActor<AActor>(BattleEnemyClass, Spot->GetComponentTransform(), SpawnParams);
		ULTCombatantComponent* EnemyCombatant = Enemy ? Enemy->FindComponentByClass<ULTCombatantComponent>() : nullptr;
		if (!EnemyCombatant)
		{
			UE_LOG(LogLTBattle, Warning, TEXT("StartBattle: BattleEnemyClass has no LTCombatantComponent."));
			if (Enemy)
			{
				Enemy->Destroy();
			}
			continue;
		}

		EnemyCombatant->InitFromEnemyRow(*Row);
		EnemyCombatant->Team = ELTTeam::Enemy;

		// Graybox-Farbe aus der Data Table auf die Materialien des Gegners (MI_GrayboxEnemy, Parameter "Color").
		TArray<UMeshComponent*> Meshes;
		Enemy->GetComponents(Meshes);
		for (UMeshComponent* Mesh : Meshes)
		{
			Mesh->SetVectorParameterValueOnMaterials(GrayboxColorParameter, FVector(Row->GrayboxColor));
		}
		SpawnedEnemies.Add(Enemy);
		Combatants.Add(EnemyCombatant);
		bFleeBlocked |= Row->bBlocksFlee;
	}

	if (Combatants.Num() < 2)
	{
		UE_LOG(LogLTBattle, Warning, TEXT("StartBattle: no enemies could be spawned."));
		Combatants.Reset();
		HeroPawn = nullptr;
		CurrentArena = nullptr;
		CurrentOverworldEnemy = nullptr;
		return false;
	}

	Queue = FLTTurnQueue();
	for (int32 Id = 0; Id < Combatants.Num(); ++Id)
	{
		Queue.Add(Id, Combatants[Id]->Stats.Speed);
	}
	Stream.GenerateNewSeed();

	// Ein Gegner kann den lesenden (stillstehenden) Helden erreichen: Textbox vor dem Kampf schließen.
	if (ULTTextBoxSubsystem* TextBox = GetWorld()->GetSubsystem<ULTTextBoxSubsystem>())
	{
		TextBox->Close();
	}

	// Ab hier kein zweiter Kampfstart und keine Bewegung mehr; der Wechsel in die Arena folgt nach dem Abblenden.
	SetPlayerBattleInput(true);
	State = ELTBattleState::EnemyTurn;
	FadeOutThen([this]() { EnterArena(); });
	return true;
}

void ALTBattleManager::EnterArena()
{
	if (!HeroPawn || !CurrentArena)
	{
		return;
	}
	const USceneComponent* HeroSpot = CurrentArena->HeroSpot;
	TeleportPawn(HeroPawn, HeroSpot->GetComponentLocation(), HeroSpot->GetComponentRotation(), true);

	if (APlayerController* PC = GetHeroController())
	{
		// Hinter der Blende wäre eine Kamerafahrt unsichtbar.
		PC->SetViewTargetWithBlend(CurrentArena, TransitionFadeSeconds > 0.0f ? 0.0f : CameraBlendTime);
		if (BattleHUDClass)
		{
			BattleHUD = CreateWidget<UUserWidget>(PC, BattleHUDClass);
			if (BattleHUD)
			{
				BattleHUD->AddToViewport();
			}
		}
	}
	FadeIn();

	OnBattleStarted.Broadcast();
	AdvanceTurn();
}

APlayerController* ALTBattleManager::GetHeroController() const
{
	return HeroPawn ? Cast<APlayerController>(HeroPawn->GetController()) : nullptr;
}

void ALTBattleManager::FadeOutThen(TFunction<void()> Then)
{
	APlayerController* PC = GetHeroController();
	if (!PC || !PC->PlayerCameraManager || TransitionFadeSeconds <= 0.0f)
	{
		Then();
		return;
	}
	bInTransition = true;
	PC->PlayerCameraManager->StartCameraFade(0.0f, 1.0f, TransitionFadeSeconds, FLinearColor::Black, false, true);
	GetWorldTimerManager().SetTimer(TransitionTimer, FTimerDelegate::CreateWeakLambda(this, [this, Then = MoveTemp(Then)]()
	{
		bInTransition = false;
		Then();
	}), TransitionFadeSeconds, false);
}

void ALTBattleManager::FadeIn()
{
	APlayerController* PC = GetHeroController();
	if (PC && PC->PlayerCameraManager && TransitionFadeSeconds > 0.0f)
	{
		PC->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, TransitionFadeSeconds, FLinearColor::Black, false, false);
	}
}

void ALTBattleManager::SubmitAttack(ULTCombatantComponent* Target)
{
	if (State != ELTBattleState::PlayerTurn || !Target || Target->Team != ELTTeam::Enemy
		|| !Target->IsAlive() || !Combatants.Contains(Target))
	{
		return;
	}

	ResolveAttack(GetHeroCombatant(), Target);
	if (!CheckOutcome())
	{
		AdvanceTurn();
	}
}

void ALTBattleManager::SubmitDefend()
{
	if (State != ELTBattleState::PlayerTurn)
	{
		return;
	}

	GetHeroCombatant()->bDefending = true;
	AdvanceTurn();
}

TArray<ULTCombatantComponent*> ALTBattleManager::GetTurnPreview(int32 Count) const
{
	TArray<ULTCombatantComponent*> Result;
	for (const int32 Id : Queue.Preview(Count))
	{
		if (Combatants.IsValidIndex(Id))
		{
			Result.Add(Combatants[Id]);
		}
	}
	return Result;
}

TArray<ULTCombatantComponent*> ALTBattleManager::GetLivingEnemies() const
{
	TArray<ULTCombatantComponent*> Result;
	for (int32 Id = HeroId + 1; Id < Combatants.Num(); ++Id)
	{
		if (Combatants[Id] && Combatants[Id]->IsAlive())
		{
			Result.Add(Combatants[Id]);
		}
	}
	return Result;
}

ULTCombatantComponent* ALTBattleManager::GetHeroCombatant() const
{
	return Combatants.IsValidIndex(HeroId) ? Combatants[HeroId].Get() : nullptr;
}

ELTBattleState ALTBattleManager::GetState() const
{
	return State;
}

bool ALTBattleManager::IsEncounterImmune() const
{
	const UWorld* World = GetWorld();
	return World && World->GetTimeSeconds() < ImmunityEndTime;
}

void ALTBattleManager::FinishBattle()
{
	if (bInTransition)
	{
		return;
	}
	if (State == ELTBattleState::Defeat)
	{
		if (BattleHUD)
		{
			BattleHUD->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		FadeOutThen([this]() { RestartAfterDefeat(); });
		return;
	}
	if (State != ELTBattleState::Victory)
	{
		return;
	}
	ReturnToWorld(true);
}

void ALTBattleManager::RestartAfterDefeat()
{
	if (ULTWorldStateSubsystem* WorldState = GetGameInstance() ? GetGameInstance()->GetSubsystem<ULTWorldStateSubsystem>() : nullptr)
	{
		WorldState->RestartFromLastSave(this);
	}
	else
	{
		UGameplayStatics::OpenLevel(this, FName(UGameplayStatics::GetCurrentLevelName(this)));
	}
}

void ALTBattleManager::ReturnToWorld(bool bVictory)
{
	if (bInTransition)
	{
		return;
	}
	GetWorldTimerManager().ClearTimer(EnemyTurnTimer);
	// HUD bleibt beim Abblenden sichtbar (Sieg-Fenster, „Flucht gelungen“), nimmt aber keine Klicks mehr an.
	if (BattleHUD)
	{
		BattleHUD->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	FadeOutThen([this, bVictory]() { CompleteReturnToWorld(bVictory); });
}

void ALTBattleManager::CompleteReturnToWorld(bool bVictory)
{
	for (AActor* Enemy : SpawnedEnemies)
	{
		if (IsValid(Enemy))
		{
			Enemy->Destroy();
		}
	}
	if (IsValid(CurrentOverworldEnemy))
	{
		ULTOverworldEnemyComponent* WorldEnemy = CurrentOverworldEnemy->FindComponentByClass<ULTOverworldEnemyComponent>();
		if (bVictory)
		{
			if (WorldEnemy)
			{
				WorldEnemy->SetDefeated();
			}
			else
			{
				CurrentOverworldEnemy->Destroy();
			}
		}
		else if (WorldEnemy)
		{
			WorldEnemy->ReturnHome();
		}
	}

	if (HeroPawn)
	{
		if (ULTCombatantComponent* Hero = GetHeroCombatant())
		{
			Hero->bDefending = false;
		}
		TeleportPawn(HeroPawn, SavedHeroTransform.GetLocation(), SavedHeroTransform.Rotator(), false);
		if (APlayerController* PC = GetHeroController())
		{
			PC->SetViewTargetWithBlend(HeroPawn, TransitionFadeSeconds > 0.0f ? 0.0f : CameraBlendTime);
		}
	}
	SetPlayerBattleInput(false);
	FadeIn();

	if (BattleHUD)
	{
		BattleHUD->RemoveFromParent();
		BattleHUD = nullptr;
	}

	ImmunityEndTime = GetWorld()->GetTimeSeconds() + PostBattleImmunitySeconds;

	Combatants.Reset();
	SpawnedEnemies.Reset();
	Queue = FLTTurnQueue();
	CurrentActor = nullptr;
	CurrentArena = nullptr;
	CurrentOverworldEnemy = nullptr;
	HeroPawn = nullptr;
	State = ELTBattleState::Idle;
	OnReturnedToWorld.Broadcast();
}

int32 ALTBattleManager::SumExperience(const TArray<ULTCombatantComponent*>& Enemies)
{
	int32 Sum = 0;
	for (const ULTCombatantComponent* Enemy : Enemies)
	{
		if (Enemy)
		{
			Sum += Enemy->ExperienceReward;
		}
	}
	return Sum;
}

void ALTBattleManager::AdvanceTurn()
{
	const int32 Id = Queue.PopNext();
	if (!ensureMsgf(Combatants.IsValidIndex(Id), TEXT("AdvanceTurn: turn queue returned invalid id %d (%d combatants), battle cannot continue."),
		Id, Combatants.Num()))
	{
		return;
	}

	CurrentActor = Combatants[Id];
	if (Id == HeroId)
	{
		// Verteidigung gilt bis zum nächsten eigenen Zug.
		CurrentActor->bDefending = false;
		State = ELTBattleState::PlayerTurn;
		OnTurnStarted.Broadcast(CurrentActor);
		return;
	}

	State = ELTBattleState::EnemyTurn;
	OnTurnStarted.Broadcast(CurrentActor);
	GetWorldTimerManager().SetTimer(EnemyTurnTimer, this, &ALTBattleManager::ExecuteEnemyTurn, EnemyTurnDelay, false);
}

void ALTBattleManager::ExecuteEnemyTurn()
{
	if (State != ELTBattleState::EnemyTurn)
	{
		return;
	}

	if (CurrentActor && CurrentActor->IsAlive())
	{
		switch (CurrentActor->NextEnemyAction(Stream.FRand()))
		{
		case ELTEnemyAction::Charge:
			// Vorwarnung: eine Runde Zeit zum Verteidigen.
			OnActionUsed.Broadcast(CurrentActor, NSLOCTEXT("LostTower", "ActionCharge", "sammelt Kraft …"));
			break;
		case ELTEnemyAction::ChargedStrike:
		{
			ULTCombatantComponent* Hero = GetHeroCombatant();
			OnActionUsed.Broadcast(CurrentActor, NSLOCTEXT("LostTower", "ActionChargedStrike", "Wuchtschlag"));
			const int32 Base = LTCombatMath::PhysicalDamage(
				CurrentActor->Stats.Strength, Hero->Stats.Defense, Hero->bDefending, LTCombatMath::RollVariance(Stream));
			ApplyDamage(Hero, LTCombatMath::ChargedDamage(Base, CurrentActor->GetChargeMultiplier()));
			break;
		}
		default:
			ResolveAttack(CurrentActor, GetHeroCombatant());
			break;
		}
	}
	if (!CheckOutcome())
	{
		AdvanceTurn();
	}
}

void ALTBattleManager::ResolveAttack(ULTCombatantComponent* Attacker, ULTCombatantComponent* Target)
{
	if (!Attacker || !Target)
	{
		return;
	}

	OnActionUsed.Broadcast(Attacker, NSLOCTEXT("LostTower", "ActionAttack", "Angriff"));
	const int32 Damage = LTCombatMath::PhysicalDamage(
		Attacker->Stats.Strength, Target->Stats.Defense, Target->bDefending, LTCombatMath::RollVariance(Stream));
	ApplyDamage(Target, Damage);
}

bool ALTBattleManager::CheckOutcome()
{
	TArray<FLTCombatStats> HeroStats;
	TArray<FLTCombatStats> EnemyStats;
	TArray<ULTCombatantComponent*> Enemies;
	for (int32 Id = 0; Id < Combatants.Num(); ++Id)
	{
		if (Id == HeroId)
		{
			HeroStats.Add(Combatants[Id]->Stats);
		}
		else
		{
			EnemyStats.Add(Combatants[Id]->Stats);
			Enemies.Add(Combatants[Id]);
		}
	}

	switch (LTCombatMath::EvaluateOutcome(HeroStats, EnemyStats))
	{
	case ELTBattleOutcome::Victory:
	{
		const int32 Experience = SumExperience(Enemies);
		int32 LevelsGained = 0;
		ULTCombatantComponent* Hero = GetHeroCombatant();
		if (HeroGrowth)
		{
			// Level-Up setzt Basiswerte neu: Ausrüstungsbonus vorher ab-, danach wieder aufschlagen.
			ULTEquipmentComponent* Equipment = HeroPawn ? HeroPawn->FindComponentByClass<ULTEquipmentComponent>() : nullptr;
			if (Equipment)
			{
				Equipment->RemoveAppliedBonusFrom(*Hero);
			}
			LevelsGained = LTLeveling::AddExperience(Hero->Stats, Experience, *HeroGrowth);
			if (Equipment)
			{
				Equipment->RefreshBonusOn(*Hero);
			}
			Hero->OnHealthChanged.Broadcast(Hero->Stats.HP, Hero->Stats.MaxHP);
		}
		else
		{
			UE_LOG(LogLTBattle, Warning, TEXT("CheckOutcome: HeroGrowth not set, no experience applied."));
		}
		State = ELTBattleState::Victory;
		OnBattleEnded.Broadcast(true, Experience, LevelsGained);
		return true;
	}
	case ELTBattleOutcome::Defeat:
		State = ELTBattleState::Defeat;
		OnBattleEnded.Broadcast(false, 0, 0);
		return true;
	default:
		return false;
	}
}

void ALTBattleManager::SetPlayerBattleInput(bool bInBattle)
{
	APlayerController* PC = HeroPawn ? Cast<APlayerController>(HeroPawn->GetController()) : nullptr;
	if (!PC)
	{
		return;
	}

	if (bInBattle)
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(Mode);
		PC->SetShowMouseCursor(true);
		PC->SetIgnoreMoveInput(true);
		PC->SetIgnoreLookInput(true);
	}
	else
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
		PC->ResetIgnoreMoveInput();
		PC->ResetIgnoreLookInput();
	}
}

// ---------------------------------------------------------------- M2a: Technik, Item, Flucht

TArray<FName> ALTBattleManager::GetAvailableTechniques() const
{
	const ULTCombatantComponent* Hero = GetHeroCombatant();
	if (!TechniqueTable || !Hero)
	{
		return {};
	}
	return LTTechniques::Available(*TechniqueTable, Hero->Stats.Level);
}

bool ALTBattleManager::CanUseTechnique(FName Technique) const
{
	const ULTCombatantComponent* Hero = GetHeroCombatant();
	const FLTTechniqueRow* Row = FindTechnique(Technique);
	return Hero && Row && GetAvailableTechniques().Contains(Technique) && Hero->Stats.MP >= Row->MPCost;
}

void ALTBattleManager::SubmitTechnique(FName Technique, ULTCombatantComponent* Target)
{
	if (State != ELTBattleState::PlayerTurn || !CanUseTechnique(Technique))
	{
		return;
	}
	const FLTTechniqueRow* Row = FindTechnique(Technique);
	ULTCombatantComponent* Hero = GetHeroCombatant();

	TArray<ULTCombatantComponent*> Targets;
	if (Row->Scope == ELTTargetScope::AllEnemies)
	{
		Targets = GetLivingEnemies();
	}
	else
	{
		if (!Target || Target->Team != ELTTeam::Enemy || !Target->IsAlive() || !Combatants.Contains(Target))
		{
			return;
		}
		Targets.Add(Target);
	}

	Hero->SpendMP(Row->MPCost);
	OnActionUsed.Broadcast(Hero, Row->DisplayName);
	for (ULTCombatantComponent* Each : Targets)
	{
		if (Each->IsAlive())
		{
			ResolveTechniqueHit(*Row, Each);
		}
	}

	if (!CheckOutcome())
	{
		AdvanceTurn();
	}
}

FText ALTBattleManager::GetTechniqueLabel(FName Technique) const
{
	const FLTTechniqueRow* Row = FindTechnique(Technique);
	if (!Row)
	{
		return FText::FromName(Technique);
	}
	return FText::Format(NSLOCTEXT("LostTower", "TechniqueLabel", "{0} ({1} MP)"), Row->DisplayName, FText::AsNumber(Row->MPCost));
}

TArray<FName> ALTBattleManager::GetBattleItems() const
{
	TArray<FName> Result;
	if (const ULTInventoryComponent* Inventory = GetHeroInventory())
	{
		for (const FName& Id : Inventory->GetItemIds())
		{
			const FLTItemRow* Row = FindItem(Id);
			if (Row && Row->Effect != ELTItemEffect::Revive)
			{
				Result.Add(Id);
			}
		}
	}
	return Result;
}

bool ALTBattleManager::CanUseItem(FName Item) const
{
	const ULTCombatantComponent* Hero = GetHeroCombatant();
	const ULTInventoryComponent* Inventory = GetHeroInventory();
	const FLTItemRow* Row = FindItem(Item);
	if (!Hero || !Inventory || !Row || Row->Effect == ELTItemEffect::Revive || Inventory->GetCount(Item) <= 0)
	{
		return false;
	}
	FLTCombatStats Preview = Hero->Stats;
	return LTItems::Apply(Preview, *Row) > 0;
}

void ALTBattleManager::SubmitItem(FName Item)
{
	if (State != ELTBattleState::PlayerTurn || !CanUseItem(Item))
	{
		return;
	}
	const FLTItemRow* Row = FindItem(Item);
	ULTCombatantComponent* Hero = GetHeroCombatant();

	GetHeroInventory()->ConsumeItem(Item);
	OnActionUsed.Broadcast(Hero, Row->DisplayName);
	LTItems::Apply(Hero->Stats, *Row);
	Hero->BroadcastStats();
	AdvanceTurn();
}

FText ALTBattleManager::GetItemLabel(FName Item) const
{
	return ULTMenuLibrary::GetItemLabel(ItemTable, Item, GetHeroInventory());
}

bool ALTBattleManager::CanFlee() const
{
	return !bFleeBlocked && GetHeroCombatant() != nullptr;
}

void ALTBattleManager::SubmitFlee()
{
	if (State != ELTBattleState::PlayerTurn || !CanFlee())
	{
		return;
	}
	ULTCombatantComponent* Hero = GetHeroCombatant();

	int32 FastestEnemySpeed = 0;
	for (const ULTCombatantComponent* Enemy : GetLivingEnemies())
	{
		FastestEnemySpeed = FMath::Max(FastestEnemySpeed, Enemy->Stats.Speed);
	}

	if (Stream.FRand() < LTCombatMath::FleeChance(Hero->Stats.Speed, FastestEnemySpeed))
	{
		OnActionUsed.Broadcast(Hero, NSLOCTEXT("LostTower", "FleeSuccess", "Flucht gelungen"));
		ReturnToWorld(false);
		return;
	}

	OnActionUsed.Broadcast(Hero, NSLOCTEXT("LostTower", "FleeFailed", "Flucht misslungen"));
	AdvanceTurn();
}

void ALTBattleManager::ApplyDamage(ULTCombatantComponent* Target, int32 Damage)
{
	const int32 Dealt = Target->ReceiveDamage(Damage);
	OnDamageDealt.Broadcast(Target, Dealt);

	if (Target->IsAlive())
	{
		// Phase 2: einmalig unter der Wut-Schwelle (nur lebende Gegner).
		if (Target->Team == ELTTeam::Enemy && Target->TryEnrage())
		{
			OnActionUsed.Broadcast(Target, NSLOCTEXT("LostTower", "ActionEnrage", "gerät in Wut!"));
		}
		return;
	}
	if (Target->Team == ELTTeam::Enemy)
	{
		Queue.Remove(Combatants.IndexOfByKey(Target));
		if (AActor* EnemyActor = Target->GetOwner())
		{
			EnemyActor->SetActorHiddenInGame(true);
			EnemyActor->SetActorEnableCollision(false);
		}
	}
	else if (Target == GetHeroCombatant())
	{
		TryReviveHero();
	}
}

void ALTBattleManager::ResolveTechniqueHit(const FLTTechniqueRow& Technique, ULTCombatantComponent* Target)
{
	const ULTCombatantComponent* Hero = GetHeroCombatant();
	const int32 AttackStat = Technique.Kind == ELTTechniqueKind::Magic ? Hero->Stats.Magic : Hero->Stats.Strength;
	const float Multiplier = LTCombatMath::ElementMultiplier(Technique.Element, Target->Weakness, Target->Resistance);
	// Vor dem Schaden melden, damit das HUD die Schadenszeile passend ergänzen kann.
	if (!FMath::IsNearlyEqual(Multiplier, 1.0f))
	{
		OnElementHit.Broadcast(Target, Multiplier);
	}
	const int32 Damage = LTCombatMath::TechniqueDamage(
		AttackStat, Target->Stats.Defense, Technique.Power, Multiplier, Target->bDefending, LTCombatMath::RollVariance(Stream));
	ApplyDamage(Target, Damage);
}

bool ALTBattleManager::TryReviveHero()
{
	ULTCombatantComponent* Hero = GetHeroCombatant();
	ULTInventoryComponent* Inventory = GetHeroInventory();
	if (!Hero || !Inventory || Hero->IsAlive())
	{
		return false;
	}
	for (const FName& Id : Inventory->GetItemIds())
	{
		const FLTItemRow* Row = FindItem(Id);
		if (Row && Row->Effect == ELTItemEffect::Revive && Inventory->ConsumeItem(Id))
		{
			LTItems::Apply(Hero->Stats, *Row);
			Hero->BroadcastStats();
			OnHeroRevived.Broadcast();
			return true;
		}
	}
	return false;
}

ULTInventoryComponent* ALTBattleManager::GetHeroInventory() const
{
	return HeroPawn ? HeroPawn->FindComponentByClass<ULTInventoryComponent>() : nullptr;
}

const FLTTechniqueRow* ALTBattleManager::FindTechnique(FName Technique) const
{
	return TechniqueTable ? TechniqueTable->FindRow<FLTTechniqueRow>(Technique, TEXT("FindTechnique"), false) : nullptr;
}

const FLTItemRow* ALTBattleManager::FindItem(FName Item) const
{
	return ItemTable ? ItemTable->FindRow<FLTItemRow>(Item, TEXT("FindItem"), false) : nullptr;
}
