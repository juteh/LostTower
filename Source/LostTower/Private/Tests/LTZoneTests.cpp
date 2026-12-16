#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "World/LTZoneGate.h"

namespace LTTestM5a
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTZoneGateShouldTravelTest, "LostTower.Zone.GateShouldTravel", LTTestM5a::Flags)
bool FLTZoneGateShouldTravelTest::RunTest(const FString& Parameters)
{
	// Parameter: bIsPlayerPawn, bBattleActive, bTravelling, bArmed, bHasTarget
	TestTrue(TEXT("Spieler, kein Kampf, scharf, Ziel"), LTZoneGate::ShouldTravel(true, false, false, true, true));
	TestFalse(TEXT("kein Spieler (Gegner)"), LTZoneGate::ShouldTravel(false, false, false, true, true));
	TestFalse(TEXT("Kampf läuft"), LTZoneGate::ShouldTravel(true, true, false, true, true));
	TestFalse(TEXT("schon unterwegs"), LTZoneGate::ShouldTravel(true, false, true, true, true));
	TestFalse(TEXT("noch nicht scharf (gerade angekommen)"), LTZoneGate::ShouldTravel(true, false, false, false, true));
	TestFalse(TEXT("kein Ziel"), LTZoneGate::ShouldTravel(true, false, false, true, false));
	return true;
}

#endif
