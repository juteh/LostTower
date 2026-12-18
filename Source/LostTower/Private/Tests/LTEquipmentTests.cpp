#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Combat/LTCombatantComponent.h"
#include "Items/LTEquipment.h"
#include "Items/LTEquipmentComponent.h"
#include "Items/LTInventoryComponent.h"
#include "UI/LTMenuLibrary.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"

namespace LTTestM2b
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FLTEquipmentRow Gear(const TCHAR* Name, ELTEquipSlot Slot, int32 ST, int32 MA, int32 VE, int32 GE, int32 HP, int32 MP)
	{
		FLTEquipmentRow Row;
		Row.DisplayName = FText::FromString(Name);
		Row.Slot = Slot;
		Row.Strength = ST;
		Row.Magic = MA;
		Row.Defense = VE;
		Row.Speed = GE;
		Row.MaxHP = HP;
		Row.MaxMP = MP;
		return Row;
	}

	UDataTable* EquipmentTable()
	{
		UDataTable* Table = NewObject<UDataTable>(GetTransientPackage());
		Table->RowStruct = FLTEquipmentRow::StaticStruct();
		Table->AddRow(TEXT("Driftwood"), Gear(TEXT("Treibholzknüppel"), ELTEquipSlot::Weapon, 2, 0, 0, 0, 0, 0));
		Table->AddRow(TEXT("BronzeSword"), Gear(TEXT("Bronzeschwert"), ELTEquipSlot::Weapon, 5, 0, 0, 0, 0, 0));
		Table->AddRow(TEXT("RuneBlade"), Gear(TEXT("Runenklinge"), ELTEquipSlot::Weapon, 9, 3, 0, 0, 0, 0));
		Table->AddRow(TEXT("ScaleMail"), Gear(TEXT("Schuppenpanzer"), ELTEquipSlot::Armor, 0, 0, 7, -1, 20, 0));
		Table->AddRow(TEXT("MageRing"), Gear(TEXT("Magierring"), ELTEquipSlot::Accessory, 0, 4, 0, 0, 0, 10));
		return Table;
	}

	UDataTable* ItemTable()
	{
		UDataTable* Table = NewObject<UDataTable>(GetTransientPackage());
		Table->RowStruct = FLTItemRow::StaticStruct();
		FLTItemRow Potion;
		Potion.DisplayName = FText::FromString(TEXT("Heiltrank"));
		Potion.Effect = ELTItemEffect::RestoreHP;
		Potion.Amount = 30;
		Table->AddRow(TEXT("Potion"), Potion);
		FLTItemRow Ether;
		Ether.DisplayName = FText::FromString(TEXT("Manatrank"));
		Ether.Effect = ELTItemEffect::RestoreMP;
		Ether.Amount = 15;
		Table->AddRow(TEXT("Ether"), Ether);
		return Table;
	}

	FLTCombatStats BaseStats()
	{
		FLTCombatStats S;
		S.Strength = 10;
		S.Magic = 6;
		S.Defense = 5;
		S.Speed = 8;
		S.MaxHP = 40;
		S.HP = 40;
		S.MaxMP = 10;
		S.MP = 10;
		return S;
	}

	struct FRig
	{
		ULTEquipmentComponent* Equipment;
		ULTInventoryComponent* Inventory;
		ULTCombatantComponent* Combatant;
	};

	FRig MakeRig()
	{
		FRig Rig;
		Rig.Equipment = NewObject<ULTEquipmentComponent>(GetTransientPackage());
		Rig.Equipment->EquipmentTable = EquipmentTable();
		Rig.Inventory = NewObject<ULTInventoryComponent>(GetTransientPackage());
		Rig.Combatant = NewObject<ULTCombatantComponent>(GetTransientPackage());
		Rig.Combatant->Stats = BaseStats();
		return Rig;
	}

	FString JoinNames(const TArray<FName>& Names)
	{
		return FString::JoinBy(Names, TEXT(","), [](const FName& N) { return N.ToString(); });
	}
}

// ---------------------------------------------------------------- LTEquipment (Task 2)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTEquipmentSumBonusTest, "LostTower.Equipment.SumBonus", LTTestM2b::Flags)
bool FLTEquipmentSumBonusTest::RunTest(const FString& Parameters)
{
	TMap<ELTEquipSlot, FName> Equipped;
	Equipped.Add(ELTEquipSlot::Weapon, TEXT("BronzeSword"));
	Equipped.Add(ELTEquipSlot::Accessory, TEXT("MageRing"));
	Equipped.Add(ELTEquipSlot::Shield, TEXT("Missing"));
	const FLTStatBonus Sum = LTEquipment::SumBonus(*LTTestM2b::EquipmentTable(), Equipped);
	TestEqual(TEXT("strength"), Sum.Strength, 5);
	TestEqual(TEXT("magic"), Sum.Magic, 4);
	TestEqual(TEXT("maxmp"), Sum.MaxMP, 10);
	TestEqual(TEXT("defense"), Sum.Defense, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTEquipmentRoundtripTest, "LostTower.Equipment.AddRemoveRoundtrip", LTTestM2b::Flags)
bool FLTEquipmentRoundtripTest::RunTest(const FString& Parameters)
{
	FLTCombatStats S = LTTestM2b::BaseStats();
	FLTStatBonus Bonus;
	Bonus.Defense = 7;
	Bonus.Speed = -1;
	Bonus.MaxHP = 20;
	LTEquipment::AddBonus(S, Bonus, 1);
	TestEqual(TEXT("defense up"), S.Defense, 12);
	TestEqual(TEXT("speed down"), S.Speed, 7);
	TestEqual(TEXT("maxhp up"), S.MaxHP, 60);
	TestEqual(TEXT("hp unchanged"), S.HP, 40);
	LTEquipment::AddBonus(S, Bonus, -1);
	TestEqual(TEXT("defense back"), S.Defense, 5);
	TestEqual(TEXT("speed back"), S.Speed, 8);
	TestEqual(TEXT("maxhp back"), S.MaxHP, 40);
	TestEqual(TEXT("hp back"), S.HP, 40);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTEquipmentClampTest, "LostTower.Equipment.ClampVitals", LTTestM2b::Flags)
bool FLTEquipmentClampTest::RunTest(const FString& Parameters)
{
	FLTCombatStats S = LTTestM2b::BaseStats();
	S.HP = 50;
	S.MP = 12;
	LTEquipment::ClampVitals(S);
	TestEqual(TEXT("hp clamped"), S.HP, 40);
	TestEqual(TEXT("mp clamped"), S.MP, 10);
	S.HP = 5;
	LTEquipment::ClampVitals(S);
	TestEqual(TEXT("low hp kept"), S.HP, 5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTEquipmentFormatBonusTest, "LostTower.Equipment.FormatBonus", LTTestM2b::Flags)
bool FLTEquipmentFormatBonusTest::RunTest(const FString& Parameters)
{
	FLTStatBonus Rune;
	Rune.Strength = 9;
	Rune.Magic = 3;
	TestEqual(TEXT("rune"), LTEquipment::FormatBonus(Rune), FString(TEXT("ST +9, MA +3")));
	FLTStatBonus Scale;
	Scale.Defense = 7;
	Scale.Speed = -1;
	Scale.MaxHP = 20;
	TestEqual(TEXT("scale"), LTEquipment::FormatBonus(Scale), FString(TEXT("VE +7, GE -1, HP +20")));
	TestEqual(TEXT("none"), LTEquipment::FormatBonus(FLTStatBonus()), FString(TEXT("keine Boni")));
	return true;
}

// ---------------------------------------------------------------- Equipment component (Task 3)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTEquipMovesTest, "LostTower.Equipment.EquipMovesFromInventory", LTTestM2b::Flags)
bool FLTEquipMovesTest::RunTest(const FString& Parameters)
{
	LTTestM2b::FRig R = LTTestM2b::MakeRig();
	R.Inventory->AddItem(TEXT("BronzeSword"), 1);
	TestTrue(TEXT("equip"), R.Equipment->EquipWith(TEXT("BronzeSword"), *R.Inventory, *R.Combatant));
	TestEqual(TEXT("inventory"), R.Inventory->GetCount(TEXT("BronzeSword")), 0);
	TestEqual(TEXT("slot"), R.Equipment->GetEquipped(ELTEquipSlot::Weapon), FName(TEXT("BronzeSword")));
	TestEqual(TEXT("strength"), R.Combatant->Stats.Strength, 15);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTEquipSwapTest, "LostTower.Equipment.EquipSwapReturnsOld", LTTestM2b::Flags)
bool FLTEquipSwapTest::RunTest(const FString& Parameters)
{
	LTTestM2b::FRig R = LTTestM2b::MakeRig();
	R.Inventory->AddItem(TEXT("Driftwood"), 1);
	R.Inventory->AddItem(TEXT("BronzeSword"), 1);
	R.Equipment->EquipWith(TEXT("Driftwood"), *R.Inventory, *R.Combatant);
	TestEqual(TEXT("driftwood strength"), R.Combatant->Stats.Strength, 12);
	TestTrue(TEXT("swap"), R.Equipment->EquipWith(TEXT("BronzeSword"), *R.Inventory, *R.Combatant));
	TestEqual(TEXT("driftwood back"), R.Inventory->GetCount(TEXT("Driftwood")), 1);
	TestEqual(TEXT("sword used"), R.Inventory->GetCount(TEXT("BronzeSword")), 0);
	TestEqual(TEXT("sword strength"), R.Combatant->Stats.Strength, 15);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTEquipNotOwnedTest, "LostTower.Equipment.EquipNotOwnedFails", LTTestM2b::Flags)
bool FLTEquipNotOwnedTest::RunTest(const FString& Parameters)
{
	LTTestM2b::FRig R = LTTestM2b::MakeRig();
	TestFalse(TEXT("equip"), R.Equipment->EquipWith(TEXT("BronzeSword"), *R.Inventory, *R.Combatant));
	TestEqual(TEXT("strength"), R.Combatant->Stats.Strength, 10);
	TestEqual(TEXT("slot empty"), R.Equipment->GetEquipped(ELTEquipSlot::Weapon), FName(NAME_None));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTEquipUnknownTest, "LostTower.Equipment.EquipUnknownIdFails", LTTestM2b::Flags)
bool FLTEquipUnknownTest::RunTest(const FString& Parameters)
{
	LTTestM2b::FRig R = LTTestM2b::MakeRig();
	R.Inventory->AddItem(TEXT("Potion"), 1);
	TestFalse(TEXT("equip"), R.Equipment->EquipWith(TEXT("Potion"), *R.Inventory, *R.Combatant));
	TestEqual(TEXT("potion kept"), R.Inventory->GetCount(TEXT("Potion")), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTUnequipTest, "LostTower.Equipment.UnequipReturnsToInventory", LTTestM2b::Flags)
bool FLTUnequipTest::RunTest(const FString& Parameters)
{
	LTTestM2b::FRig R = LTTestM2b::MakeRig();
	R.Inventory->AddItem(TEXT("BronzeSword"), 1);
	R.Equipment->EquipWith(TEXT("BronzeSword"), *R.Inventory, *R.Combatant);
	TestTrue(TEXT("unequip"), R.Equipment->UnequipWith(ELTEquipSlot::Weapon, *R.Inventory, *R.Combatant));
	TestEqual(TEXT("back in inventory"), R.Inventory->GetCount(TEXT("BronzeSword")), 1);
	TestEqual(TEXT("strength"), R.Combatant->Stats.Strength, 10);
	TestFalse(TEXT("unequip empty"), R.Equipment->UnequipWith(ELTEquipSlot::Weapon, *R.Inventory, *R.Combatant));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTEquipMaxHPClampTest, "LostTower.Equipment.MaxHPRemovalClampsHP", LTTestM2b::Flags)
bool FLTEquipMaxHPClampTest::RunTest(const FString& Parameters)
{
	LTTestM2b::FRig R = LTTestM2b::MakeRig();
	R.Inventory->AddItem(TEXT("ScaleMail"), 1);
	R.Equipment->EquipWith(TEXT("ScaleMail"), *R.Inventory, *R.Combatant);
	TestEqual(TEXT("maxhp"), R.Combatant->Stats.MaxHP, 60);
	R.Combatant->Stats.HP = 60;
	R.Equipment->UnequipWith(ELTEquipSlot::Armor, *R.Inventory, *R.Combatant);
	TestEqual(TEXT("maxhp back"), R.Combatant->Stats.MaxHP, 40);
	TestEqual(TEXT("hp clamped"), R.Combatant->Stats.HP, 40);
	TestEqual(TEXT("speed back"), R.Combatant->Stats.Speed, 8);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTEquipResetTest, "LostTower.Equipment.ResetAfterBaseChange", LTTestM2b::Flags)
bool FLTEquipResetTest::RunTest(const FString& Parameters)
{
	LTTestM2b::FRig R = LTTestM2b::MakeRig();
	R.Inventory->AddItem(TEXT("BronzeSword"), 1);
	R.Equipment->EquipWith(TEXT("BronzeSword"), *R.Inventory, *R.Combatant);
	TestEqual(TEXT("equipped strength"), R.Combatant->Stats.Strength, 15);
	FLTCombatStats NewBase = LTTestM2b::BaseStats();
	NewBase.Strength = 11;
	R.Combatant->Stats = NewBase;
	R.Equipment->ResetAppliedBonusOn(*R.Combatant);
	TestEqual(TEXT("new base + bonus"), R.Combatant->Stats.Strength, 16);
	TestEqual(TEXT("applied"), R.Equipment->AppliedBonus.Strength, 5);
	return true;
}

// ---------------------------------------------------------------- Menu library (Task 4)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTMenuFormatStatusTest, "LostTower.Menu.FormatStatus", LTTestM2b::Flags)
bool FLTMenuFormatStatusTest::RunTest(const FString& Parameters)
{
	FLTCombatStats S;
	S.Level = 3;
	S.Experience = 120;
	S.HP = 35;
	S.MaxHP = 50;
	S.MP = 8;
	S.MaxMP = 14;
	S.Strength = 12;
	S.Magic = 9;
	S.Defense = 6;
	S.Speed = 10;
	TestEqual(TEXT("status"), ULTMenuLibrary::FormatStatus(S).ToString(),
		FString(TEXT("Level 3\nEP 120\nHP 35/50\nMP 8/14\nStärke 12\nMagie 9\nVerteidigung 6\nGeschwindigkeit 10")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTMenuSlotLabelsTest, "LostTower.Menu.SlotLabels", LTTestM2b::Flags)
bool FLTMenuSlotLabelsTest::RunTest(const FString& Parameters)
{
	const TArray<ELTEquipSlot> Slots = ULTMenuLibrary::GetAllSlots();
	TestEqual(TEXT("count"), Slots.Num(), 5);
	TArray<FString> Labels;
	for (ELTEquipSlot Slot : Slots)
	{
		Labels.Add(ULTMenuLibrary::GetSlotLabel(Slot).ToString());
	}
	TestEqual(TEXT("labels"), FString::Join(Labels, TEXT(",")), FString(TEXT("Waffe,Schild,Helm,Rüstung,Accessoire")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTMenuTechniquesTest, "LostTower.Menu.FormatKnownTechniques", LTTestM2b::Flags)
bool FLTMenuTechniquesTest::RunTest(const FString& Parameters)
{
	UDataTable* Table = NewObject<UDataTable>(GetTransientPackage());
	Table->RowStruct = FLTTechniqueRow::StaticStruct();
	FLTTechniqueRow PowerStrike;
	PowerStrike.DisplayName = FText::FromString(TEXT("Kraftschlag"));
	PowerStrike.MPCost = 3;
	PowerStrike.UnlockLevel = 2;
	Table->AddRow(TEXT("PowerStrike"), PowerStrike);
	FLTTechniqueRow Fireball;
	Fireball.DisplayName = FText::FromString(TEXT("Feuerball"));
	Fireball.MPCost = 3;
	Fireball.UnlockLevel = 1;
	Table->AddRow(TEXT("Fireball"), Fireball);
	TestEqual(TEXT("level 1"), ULTMenuLibrary::FormatKnownTechniques(Table, 1).ToString(), FString(TEXT("Feuerball (3 MP)")));
	TestEqual(TEXT("level 2"), ULTMenuLibrary::FormatKnownTechniques(Table, 2).ToString(), FString(TEXT("Feuerball (3 MP)\nKraftschlag (3 MP)")));
	TestEqual(TEXT("level 0"), ULTMenuLibrary::FormatKnownTechniques(Table, 0).ToString(), FString(TEXT("Noch keine Techniken")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTMenuConsumablesTest, "LostTower.Menu.ConsumableIdsSkipEquipment", LTTestM2b::Flags)
bool FLTMenuConsumablesTest::RunTest(const FString& Parameters)
{
	ULTInventoryComponent* Inv = NewObject<ULTInventoryComponent>(GetTransientPackage());
	Inv->AddItem(TEXT("Potion"), 2);
	Inv->AddItem(TEXT("BronzeSword"), 1);
	Inv->AddItem(TEXT("Ether"), 1);
	TestEqual(TEXT("ids"), LTTestM2b::JoinNames(ULTMenuLibrary::GetConsumableIds(LTTestM2b::ItemTable(), Inv)), FString(TEXT("Ether,Potion")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTMenuUseItemTest, "LostTower.Menu.UseItemOn", LTTestM2b::Flags)
bool FLTMenuUseItemTest::RunTest(const FString& Parameters)
{
	UDataTable* Items = LTTestM2b::ItemTable();
	ULTInventoryComponent* Inv = NewObject<ULTInventoryComponent>(GetTransientPackage());
	Inv->AddItem(TEXT("Potion"), 2);
	ULTCombatantComponent* Hero = NewObject<ULTCombatantComponent>(GetTransientPackage());
	Hero->Stats = LTTestM2b::BaseStats();
	Hero->Stats.HP = 10;
	TestTrue(TEXT("use"), ULTMenuLibrary::UseItemOn(Items, TEXT("Potion"), Inv, Hero));
	TestEqual(TEXT("hp"), Hero->Stats.HP, 40);
	TestEqual(TEXT("count"), Inv->GetCount(TEXT("Potion")), 1);
	TestFalse(TEXT("can use at full"), ULTMenuLibrary::CanUseItemOn(Items, TEXT("Potion"), Inv, Hero));
	TestFalse(TEXT("use at full"), ULTMenuLibrary::UseItemOn(Items, TEXT("Potion"), Inv, Hero));
	TestEqual(TEXT("count kept"), Inv->GetCount(TEXT("Potion")), 1);
	TestEqual(TEXT("label"), ULTMenuLibrary::GetItemLabel(Items, TEXT("Potion"), Inv).ToString(), FString(TEXT("Heiltrank x1")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTMenuIconTest, "LostTower.Menu.GetIcon", LTTestM2b::Flags)
bool FLTMenuIconTest::RunTest(const FString& Parameters)
{
	UTexture2D* Texture = NewObject<UTexture2D>(GetTransientPackage());
	UDataTable* Items = LTTestM2b::ItemTable();
	Items->FindRow<FLTItemRow>(TEXT("Potion"), TEXT("Test"))->Icon = Texture;
	UDataTable* Gear = LTTestM2b::EquipmentTable();
	Gear->FindRow<FLTEquipmentRow>(TEXT("BronzeSword"), TEXT("Test"))->Icon = Texture;

	TestTrue(TEXT("item icon"), ULTMenuLibrary::GetIcon(Items, TEXT("Potion")) == Texture);
	TestNull(TEXT("item without icon"), ULTMenuLibrary::GetIcon(Items, TEXT("Ether")));
	TestTrue(TEXT("equipment icon"), ULTMenuLibrary::GetIcon(Gear, TEXT("BronzeSword")) == Texture);
	TestNull(TEXT("missing row"), ULTMenuLibrary::GetIcon(Gear, TEXT("Nope")));
	TestNull(TEXT("no table"), ULTMenuLibrary::GetIcon(nullptr, TEXT("Potion")));
	return true;
}

#endif
