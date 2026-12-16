#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "AI/LTEnemyAI.h"
#include "Save/LTWorldStateSubsystem.h"

namespace LTTestM2c
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTEnemyAINextPatrolIndexTest, "LostTower.EnemyAI.NextPatrolIndex", LTTestM2c::Flags)
bool FLTEnemyAINextPatrolIndexTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("0 von 3 -> 1"), LTEnemyAI::NextPatrolIndex(0, 3), 1);
	TestEqual(TEXT("2 von 3 -> 0 (Umlauf)"), LTEnemyAI::NextPatrolIndex(2, 3), 0);
	TestEqual(TEXT("Start (-1) -> 0"), LTEnemyAI::NextPatrolIndex(INDEX_NONE, 3), 0);
	TestEqual(TEXT("keine Punkte -> INDEX_NONE"), LTEnemyAI::NextPatrolIndex(0, 0), (int32)INDEX_NONE);
	TestEqual(TEXT("Index außerhalb -> 0"), LTEnemyAI::NextPatrolIndex(5, 1), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTEnemyAIShouldGiveUpTest, "LostTower.EnemyAI.ShouldGiveUp", LTTestM2c::Flags)
bool FLTEnemyAIShouldGiveUpTest::RunTest(const FString& Parameters)
{
	const TArray<FVector> Home = { FVector(0, 0, 0) };
	TestTrue(TEXT("Leine überschritten"), LTEnemyAI::ShouldGiveUp(Home, FVector(2100, 0, 0), FVector(2200, 0, 0), 2000.f, 1600.f));
	TestTrue(TEXT("Ziel zu weit weg"), LTEnemyAI::ShouldGiveUp(Home, FVector(500, 0, 0), FVector(2200, 0, 0), 2000.f, 1600.f));
	TestFalse(TEXT("beides innerhalb"), LTEnemyAI::ShouldGiveUp(Home, FVector(500, 0, 0), FVector(900, 0, 0), 2000.f, 1600.f));
	TestFalse(TEXT("nur Höhe groß"), LTEnemyAI::ShouldGiveUp(Home, FVector(0, 0, 5000), FVector(0, 0, 9000), 2000.f, 1600.f));

	// Leine gilt ab dem nächsten Punkt der Route: weit weg von Home, aber nah am Wegpunkt -> weiter jagen.
	const TArray<FVector> Route = { FVector(0, 0, 0), FVector(1300, 0, 0) };
	TestFalse(TEXT("nah am Wegpunkt"), LTEnemyAI::ShouldGiveUp(Route, FVector(2200, 0, 0), FVector(2300, 0, 0), 2000.f, 1600.f));
	TestTrue(TEXT("weit weg von allen Routenpunkten"), LTEnemyAI::ShouldGiveUp(Route, FVector(3400, 0, 0), FVector(3500, 0, 0), 2000.f, 1600.f));
	TestFalse(TEXT("keine Anker -> keine Leine"), LTEnemyAI::ShouldGiveUp(TArray<FVector>(), FVector(9000, 0, 0), FVector(9100, 0, 0), 2000.f, 1600.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTEnemyAIIgnoreSightingTest, "LostTower.EnemyAI.ShouldIgnoreSighting", LTTestM2c::Flags)
bool FLTEnemyAIIgnoreSightingTest::RunTest(const FString& Parameters)
{
	TestFalse(TEXT("alles aus"), LTEnemyAI::ShouldIgnoreSighting(false, false, false, false));
	TestTrue(TEXT("Heimkehr"), LTEnemyAI::ShouldIgnoreSighting(true, false, false, false));
	TestTrue(TEXT("besiegt"), LTEnemyAI::ShouldIgnoreSighting(false, true, false, false));
	TestTrue(TEXT("Kampfpause"), LTEnemyAI::ShouldIgnoreSighting(false, false, true, false));
	TestTrue(TEXT("Immunität"), LTEnemyAI::ShouldIgnoreSighting(false, false, false, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTWorldStateRegistryTest, "LostTower.WorldState.Registry", LTTestM2c::Flags)
bool FLTWorldStateRegistryTest::RunTest(const FString& Parameters)
{
	FLTIdSet Registry;
	Registry.Mark(TEXT("A"));
	Registry.Mark(TEXT("B"));
	TestTrue(TEXT("A besiegt"), Registry.Contains(TEXT("A")));
	TestFalse(TEXT("C nicht besiegt"), Registry.Contains(TEXT("C")));
	Registry.Mark(TEXT("A"));
	TestEqual(TEXT("doppelt zählt einmal"), Registry.Ids.Num(), 2);
	TestEqual(TEXT("Reset liefert Anzahl"), Registry.Reset(), 2);
	TestFalse(TEXT("nach Reset nicht besiegt"), Registry.Contains(TEXT("A")));
	return true;
}

#endif
