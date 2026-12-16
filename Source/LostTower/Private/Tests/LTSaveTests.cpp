#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Save/LTWorldStateSubsystem.h"
#include "Combat/LTCombatantComponent.h"
#include "Items/LTEquipmentComponent.h"
#include "Items/LTInventoryComponent.h"
#include "Save/LTSave.h"
#include "Engine/CurveTable.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"

namespace LTTestM3a
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	UCurveTable* Growth()
	{
		UCurveTable* Table = NewObject<UCurveTable>(GetTransientPackage());
		Table->CreateTableFromCSVString(
			TEXT("Name,1,2,3,4,5,6,7,8,9,10\n")
			TEXT("XPTotal,0,20,50,100,170,260,380,530,720,950\n")
			TEXT("MaxHP,40,52,65,79,94,110,127,145,164,184\n")
			TEXT("MaxMP,10,13,16,20,24,28,33,38,43,50\n")
			TEXT("Strength,8,10,12,14,16,18,21,24,27,30\n")
			TEXT("Magic,6,8,10,12,14,17,20,23,26,30\n")
			TEXT("Defense,4,5,6,8,9,11,12,14,16,18\n")
			TEXT("Speed,10,11,11,12,13,13,14,15,15,16\n"),
			ERichCurveInterpMode::RCIM_Constant);
		return Table;
	}

	UDataTable* Equipment()
	{
		UDataTable* Table = NewObject<UDataTable>(GetTransientPackage());
		Table->RowStruct = FLTEquipmentRow::StaticStruct();
		FLTEquipmentRow Sword;
		Sword.DisplayName = FText::FromString(TEXT("Bronzeschwert"));
		Sword.Slot = ELTEquipSlot::Weapon;
		Sword.Strength = 5;
		Table->AddRow(TEXT("BronzeSword"), Sword);
		return Table;
	}

	struct FHero
	{
		ULTCombatantComponent* Combatant;
		ULTInventoryComponent* Inventory;
		ULTEquipmentComponent* Equipment;
	};

	FHero MakeHero()
	{
		FHero Hero;
		Hero.Combatant = NewObject<ULTCombatantComponent>(GetTransientPackage());
		Hero.Inventory = NewObject<ULTInventoryComponent>(GetTransientPackage());
		Hero.Equipment = NewObject<ULTEquipmentComponent>(GetTransientPackage());
		Hero.Equipment->EquipmentTable = Equipment();
		return Hero;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTSaveRoundtripTest, "LostTower.Save.CaptureApplyRoundtrip", LTTestM3a::Flags)
bool FLTSaveRoundtripTest::RunTest(const FString& Parameters)
{
	UCurveTable* Growth = LTTestM3a::Growth();
	LTTestM3a::FHero Source = LTTestM3a::MakeHero();
	FLTHeroSave Save;
	Save.Level = 3;
	Save.Experience = 120;
	Save.HP = 20;
	Save.MP = 4;
	Save.Items.Add(TEXT("Potion"), 2);
	Save.Equipped.Add(ELTEquipSlot::Weapon, TEXT("BronzeSword"));
	LTSave::ApplyHero(Save, *Source.Combatant, *Source.Inventory, Source.Equipment, *Growth);

	TestEqual(TEXT("Level"), Source.Combatant->Stats.Level, 3);
	TestEqual(TEXT("Stärke = Basis(3) + Schwert"), Source.Combatant->Stats.Strength, 12 + 5);
	TestEqual(TEXT("MaxHP Level 3"), Source.Combatant->Stats.MaxHP, 65);

	FLTHeroSave Captured;
	LTSave::CaptureHero(*Source.Combatant, *Source.Inventory, Source.Equipment, Captured);
	TestEqual(TEXT("EP"), Captured.Experience, 120);
	TestEqual(TEXT("HP"), Captured.HP, 20);
	TestEqual(TEXT("MP"), Captured.MP, 4);
	TestEqual(TEXT("Potion"), Captured.Items.FindRef(TEXT("Potion")), 2);
	TestEqual(TEXT("Waffe"), Captured.Equipped.FindRef(ELTEquipSlot::Weapon), FName(TEXT("BronzeSword")));

	// Zweimal anwenden darf den Bonus nicht doppeln.
	LTTestM3a::FHero Target = LTTestM3a::MakeHero();
	LTSave::ApplyHero(Captured, *Target.Combatant, *Target.Inventory, Target.Equipment, *Growth);
	LTSave::ApplyHero(Captured, *Target.Combatant, *Target.Inventory, Target.Equipment, *Growth);
	TestEqual(TEXT("kein doppelter Bonus"), Target.Combatant->Stats.Strength, 17);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTSaveApplyClampsTest, "LostTower.Save.ApplyClamps", LTTestM3a::Flags)
bool FLTSaveApplyClampsTest::RunTest(const FString& Parameters)
{
	UCurveTable* Growth = LTTestM3a::Growth();
	LTTestM3a::FHero Hero = LTTestM3a::MakeHero();
	FLTHeroSave Save;
	Save.Level = 1;
	Save.HP = 999;
	Save.MP = -5;
	LTSave::ApplyHero(Save, *Hero.Combatant, *Hero.Inventory, nullptr, *Growth);
	TestEqual(TEXT("HP auf MaxHP"), Hero.Combatant->Stats.HP, 40);
	TestEqual(TEXT("MP nicht negativ"), Hero.Combatant->Stats.MP, 0);

	Save.HP = 0;
	LTSave::ApplyHero(Save, *Hero.Combatant, *Hero.Inventory, nullptr, *Growth);
	TestEqual(TEXT("HP mindestens 1"), Hero.Combatant->Stats.HP, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTSaveRestStatsTest, "LostTower.Save.RestStats", LTTestM3a::Flags)
bool FLTSaveRestStatsTest::RunTest(const FString& Parameters)
{
	FLTCombatStats Stats;
	Stats.MaxHP = 50;
	Stats.HP = 3;
	Stats.MaxMP = 12;
	Stats.MP = 0;
	LTSave::RestStats(Stats);
	TestEqual(TEXT("HP voll"), Stats.HP, 50);
	TestEqual(TEXT("MP voll"), Stats.MP, 12);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTSaveRegistryArrayTest, "LostTower.Save.RegistryArray", LTTestM3a::Flags)
bool FLTSaveRegistryArrayTest::RunTest(const FString& Parameters)
{
	FLTIdSet Registry;
	Registry.SetFrom({ TEXT("A"), TEXT("B") });
	TestTrue(TEXT("A"), Registry.Contains(TEXT("A")));
	TestTrue(TEXT("B"), Registry.Contains(TEXT("B")));
	TestEqual(TEXT("ToArray"), Registry.ToArray().Num(), 2);
	Registry.SetFrom({});
	TestFalse(TEXT("leer nach SetFrom({})"), Registry.Contains(TEXT("A")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTZoneWorldIdFormatTest, "LostTower.Zone.WorldIdFormat", LTTestM3a::Flags)
bool FLTZoneWorldIdFormatTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Map.Actor"), LTWorldIds::MakeId(TEXT("L_Bay"), TEXT("BP_Chest_C_1")), FName(TEXT("L_Bay.BP_Chest_C_1")));
	TestNotEqual(TEXT("gleicher Actor-Name in zwei Maps"),
		LTWorldIds::MakeId(TEXT("L_Bay"), TEXT("BP_Chest_C_1")), LTWorldIds::MakeId(TEXT("L_Jungle"), TEXT("BP_Chest_C_1")));
	TestEqual(TEXT("ohne Map kein Präfix"), LTWorldIds::MakeId(TEXT(""), TEXT("X")), FName(TEXT("X")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTZoneTravelOptionsTest, "LostTower.Zone.TravelOptions", LTTestM3a::Flags)
bool FLTZoneTravelOptionsTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("mit Tag"), LTTravel::MakeOptions(TEXT("FromBay")), FString(TEXT("Portal=FromBay")));
	TestEqual(TEXT("ohne Tag"), LTTravel::MakeOptions(NAME_None), FString());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTZoneTravelRejectsInvalidTest, "LostTower.Zone.TravelRejectsInvalid", LTTestM3a::Flags)
bool FLTZoneTravelRejectsInvalidTest::RunTest(const FString& Parameters)
{
	UGameInstance* GameInstance = NewObject<UGameInstance>(GetTransientPackage());
	ULTWorldStateSubsystem* WorldState = NewObject<ULTWorldStateSubsystem>(GameInstance);
	TestFalse(TEXT("ohne Held und Ziel"), WorldState->TravelToZone(nullptr, TSoftObjectPtr<UWorld>(), TEXT("FromBay")));
	TestFalse(TEXT("nicht unterwegs"), WorldState->IsTravelling());
	// Zielprüfung: fehlende Maps abweisen, im PIE geladene Maps (UEDPIE_<n>_-Präfix) aber zulassen.
	TestTrue(TEXT("vorhandene Map"), LTTravel::MapPackageExists(TEXT("/Game/LostTower/Maps/L_Jungle")));
	TestTrue(TEXT("PIE-Präfix einer geladenen Map"), LTTravel::MapPackageExists(TEXT("/Game/LostTower/Maps/UEDPIE_0_L_Jungle")));
	TestFalse(TEXT("fehlende Map"), LTTravel::MapPackageExists(TEXT("/Game/Nope/X")));
	TestFalse(TEXT("fehlende Map mit PIE-Präfix"), LTTravel::MapPackageExists(TEXT("/Game/Nope/UEDPIE_0_X")));
	return true;
}


#endif
