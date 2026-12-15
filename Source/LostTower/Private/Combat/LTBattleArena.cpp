#include "Combat/LTBattleArena.h"
#include "Camera/CameraComponent.h"

ALTBattleArena::ALTBattleArena()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	HeroSpot = CreateDefaultSubobject<USceneComponent>(TEXT("HeroSpot"));
	HeroSpot->SetupAttachment(RootComponent);
	HeroSpot->SetRelativeLocation(FVector(-400.f, 0.f, 0.f));

	EnemySpot0 = CreateDefaultSubobject<USceneComponent>(TEXT("EnemySpot0"));
	EnemySpot0->SetupAttachment(RootComponent);
	EnemySpot0->SetRelativeLocation(FVector(400.f, 0.f, 0.f));
	EnemySpot0->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));

	EnemySpot1 = CreateDefaultSubobject<USceneComponent>(TEXT("EnemySpot1"));
	EnemySpot1->SetupAttachment(RootComponent);
	EnemySpot1->SetRelativeLocation(FVector(450.f, -300.f, 0.f));
	EnemySpot1->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));

	EnemySpot2 = CreateDefaultSubobject<USceneComponent>(TEXT("EnemySpot2"));
	EnemySpot2->SetupAttachment(RootComponent);
	EnemySpot2->SetRelativeLocation(FVector(450.f, 300.f, 0.f));
	EnemySpot2->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));

	EnemySpots = { EnemySpot0, EnemySpot1, EnemySpot2 };

	BattleCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("BattleCamera"));
	BattleCamera->SetupAttachment(RootComponent);
	BattleCamera->SetRelativeLocation(FVector(-900.f, -700.f, 450.f));
	BattleCamera->SetRelativeRotation(FRotator(-20.f, 35.f, 0.f));
}
