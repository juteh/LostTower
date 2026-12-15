#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Save/LTWorldStateSubsystem.h"
#include "Combat/LTCombatTypes.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "UI/LTTextBox.h"
#include "World/LTChest.h"

namespace LTTestM3b
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTTextPagerTest, "LostTower.World.TextPager", LTTestM3b::Flags)
bool FLTTextPagerTest::RunTest(const FString& Parameters)
{
	FLTTextPager Pager;
	TestFalse(TEXT("anfangs zu"), Pager.IsOpen());
	TestFalse(TEXT("Advance auf geschlossenem Pager"), Pager.Advance());

	Pager.Open({ FText::FromString(TEXT("A")), FText::FromString(TEXT("B")) });
	TestTrue(TEXT("offen"), Pager.IsOpen());
	TestEqual(TEXT("Seite A"), Pager.Current().ToString(), FString(TEXT("A")));
	TestTrue(TEXT("weitere Seite"), Pager.HasMore());

	TestTrue(TEXT("Advance -> noch offen"), Pager.Advance());
	TestEqual(TEXT("Seite B"), Pager.Current().ToString(), FString(TEXT("B")));
	TestFalse(TEXT("letzte Seite"), Pager.HasMore());

	TestFalse(TEXT("Advance -> zu"), Pager.Advance());
	TestFalse(TEXT("geschlossen"), Pager.IsOpen());

	Pager.Open({});
	TestFalse(TEXT("leere Seiten öffnen nicht"), Pager.IsOpen());

	Pager.Open({ FText::FromString(TEXT("A")), FText::FromString(TEXT("B")) });
	Pager.Close();
	TestFalse(TEXT("Close schließt mitten im Text"), Pager.IsOpen());
	TestFalse(TEXT("nach Close keine weitere Seite"), Pager.HasMore());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTFormatLootTest, "LostTower.World.FormatLoot", LTTestM3b::Flags)
bool FLTFormatLootTest::RunTest(const FString& Parameters)
{
	UDataTable* Items = NewObject<UDataTable>(GetTransientPackage());
	Items->RowStruct = FLTItemRow::StaticStruct();
	FLTItemRow Potion;
	Potion.DisplayName = FText::FromString(TEXT("Heiltrank"));
	Items->AddRow(TEXT("Potion"), Potion);

	UDataTable* Equipment = NewObject<UDataTable>(GetTransientPackage());
	Equipment->RowStruct = FLTEquipmentRow::StaticStruct();
	FLTEquipmentRow Sword;
	Sword.DisplayName = FText::FromString(TEXT("Bronzeschwert"));
	Equipment->AddRow(TEXT("BronzeSword"), Sword);

	const TMap<FName, int32> Loot = { { TEXT("Potion"), 2 }, { TEXT("BronzeSword"), 1 }, { TEXT("Mystery"), 3 }, { TEXT("Nothing"), 0 } };
	TestEqual(TEXT("Namen, Mengen, nach Id sortiert, 0 ausgelassen"), ALTChest::FormatLoot(Loot, Items, Equipment).ToString(),
		FString(TEXT("Gefunden: Bronzeschwert, Mystery ×3, Heiltrank ×2")));
	TestEqual(TEXT("leer"), ALTChest::FormatLoot({}, Items, Equipment).ToString(), FString(TEXT("Leer.")));
	TestEqual(TEXT("ohne Tabellen -> Ids"), ALTChest::FormatLoot({ { TEXT("Potion"), 1 } }, nullptr, nullptr).ToString(), FString(TEXT("Gefunden: Potion")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTOpenedChestsTest, "LostTower.World.OpenedChestsSurviveRest", LTTestM3b::Flags)
bool FLTOpenedChestsTest::RunTest(const FString& Parameters)
{
	UGameInstance* GameInstance = NewObject<UGameInstance>(GetTransientPackage());
	ULTWorldStateSubsystem* WorldState = NewObject<ULTWorldStateSubsystem>(GameInstance);
	TestFalse(TEXT("anfangs zu"), WorldState->IsChestOpened(TEXT("Chest_1")));
	WorldState->MarkChestOpened(TEXT("Chest_1"));
	WorldState->MarkDefeated(TEXT("Crab"));
	TestTrue(TEXT("offen"), WorldState->IsChestOpened(TEXT("Chest_1")));
	WorldState->ResetDefeatedEnemies();
	TestFalse(TEXT("Gegner zurück"), WorldState->IsDefeated(TEXT("Crab")));
	TestTrue(TEXT("Truhe bleibt nach Rast offen"), WorldState->IsChestOpened(TEXT("Chest_1")));
	return true;
}

#endif
