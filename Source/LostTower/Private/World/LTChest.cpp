#include "World/LTChest.h"
#include "Save/LTWorldStateSubsystem.h"
#include "Combat/LTCombatTypes.h"
#include "Items/LTInventoryComponent.h"
#include "UI/LTTextBox.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

ALTChest::ALTChest()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	InteractRange = CreateDefaultSubobject<USphereComponent>(TEXT("InteractRange"));
	InteractRange->InitSphereRadius(200.0f);
	InteractRange->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	RootComponent = InteractRange;

	Base = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Base"));
	Base->SetupAttachment(RootComponent);

	LidHinge = CreateDefaultSubobject<USceneComponent>(TEXT("LidHinge"));
	LidHinge->SetupAttachment(RootComponent);
	LidHinge->SetRelativeLocation(FVector(-40, 0, 50));

	Lid = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Lid"));
	Lid->SetupAttachment(LidHinge);
}

FText ALTChest::FormatLoot(const TMap<FName, int32>& Loot, const UDataTable* Items, const UDataTable* Equipment)
{
	TArray<FName> Ids;
	for (const TPair<FName, int32>& Entry : Loot)
	{
		if (Entry.Value > 0)
		{
			Ids.Add(Entry.Key);
		}
	}
	if (Ids.Num() == 0)
	{
		return NSLOCTEXT("LostTower", "ChestEmpty", "Leer.");
	}
	Ids.Sort(FNameLexicalLess());

	TArray<FText> Parts;
	for (const FName Id : Ids)
	{
		FText Name = FText::FromName(Id);
		if (const FLTItemRow* Item = Items ? Items->FindRow<FLTItemRow>(Id, TEXT("FormatLoot"), false) : nullptr)
		{
			Name = Item->DisplayName;
		}
		else if (const FLTEquipmentRow* Gear = Equipment ? Equipment->FindRow<FLTEquipmentRow>(Id, TEXT("FormatLoot"), false) : nullptr)
		{
			Name = Gear->DisplayName;
		}
		const int32 Count = Loot[Id];
		Parts.Add(Count > 1
			? FText::Format(NSLOCTEXT("LostTower", "LootEntryCount", "{0} ×{1}"), Name, FText::AsNumber(Count))
			: Name);
	}
	return FText::Format(NSLOCTEXT("LostTower", "ChestFound", "Gefunden: {0}"),
		FText::Join(NSLOCTEXT("LostTower", "ListSeparator", ", "), Parts));
}

void ALTChest::BeginPlay()
{
	Super::BeginPlay();
	const UGameInstance* GameInstance = GetGameInstance();
	const ULTWorldStateSubsystem* WorldState = GameInstance ? GameInstance->GetSubsystem<ULTWorldStateSubsystem>() : nullptr;
	if (WorldState && WorldState->IsChestOpened(LTWorldIds::ForActor(*this)))
	{
		bOpened = true;
		SetLidAlpha(1.0f);
	}
}

void ALTChest::Interact_Implementation(APawn* Hero)
{
	if (bOpened || !Hero)
	{
		return;
	}
	bOpened = true;

	if (ULTInventoryComponent* Inventory = Hero->FindComponentByClass<ULTInventoryComponent>())
	{
		for (const TPair<FName, int32>& Entry : Loot)
		{
			if (Entry.Value > 0)
			{
				Inventory->AddItem(Entry.Key, Entry.Value);
			}
		}
	}
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (ULTWorldStateSubsystem* WorldState = GameInstance->GetSubsystem<ULTWorldStateSubsystem>())
		{
			WorldState->MarkChestOpened(LTWorldIds::ForActor(*this));
		}
	}
	if (ULTTextBoxSubsystem* TextBox = GetWorld()->GetSubsystem<ULTTextBoxSubsystem>())
	{
		TextBox->ShowPages({ FormatLoot(Loot, ItemTable, EquipmentTable) }, Hero);
	}
	SetActorTickEnabled(true);
	OnOpened(Hero);
}

FText ALTChest::GetInteractText_Implementation() const
{
	return bOpened ? FText::GetEmpty() : OpenLabel;
}

void ALTChest::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	SetLidAlpha(LidAlpha + DeltaSeconds / FMath::Max(LidOpenSeconds, KINDA_SMALL_NUMBER));
	if (LidAlpha >= 1.0f)
	{
		SetActorTickEnabled(false);
	}
}

void ALTChest::SetLidAlpha(float Alpha)
{
	LidAlpha = FMath::Clamp(Alpha, 0.0f, 1.0f);
	const float Eased = FMath::InterpEaseOut(0.0f, 1.0f, LidAlpha, 2.0f);
	LidHinge->SetRelativeRotation(FRotator(Eased * LidOpenPitch, 0.0f, 0.0f));
}
