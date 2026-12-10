#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Combat/LTCombatMath.h"
#include "Combat/LTCombatantComponent.h"
#include "Combat/LTItems.h"
#include "Combat/LTTechniques.h"
#include "Items/LTInventoryComponent.h"
#include "Engine/DataTable.h"

namespace LTTestM2
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FLTCombatStats Stats(int32 HP, int32 MaxHP, int32 MP = 0, int32 MaxMP = 0)
	{
		FLTCombatStats S;
		S.HP = HP;
		S.MaxHP = MaxHP;
		S.MP = MP;
		S.MaxMP = MaxMP;
		return S;
	}

	FLTItemRow Item(ELTItemEffect Effect, int32 Amount)
	{
		FLTItemRow Row;
		Row.Effect = Effect;
		Row.Amount = Amount;
		return Row;
	}

	FLTTechniqueRow Technique(int32 UnlockLevel)
	{
		FLTTechniqueRow Row;
		Row.UnlockLevel = UnlockLevel;
		return Row;
	}

	FString JoinNames(const TArray<FName>& Names)
	{
		return FString::JoinBy(Names, TEXT(","), [](const FName& N) { return N.ToString(); });
	}
}

// ---------------------------------------------------------------- Combat math (Task 2)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTElementMultiplierTest, "LostTower.Combat.ElementMultiplier", LTTestM2::Flags)
bool FLTElementMultiplierTest::RunTest(const FString& Parameters)
{
	using namespace LTCombatMath;
	TestEqual(TEXT("weakness"), ElementMultiplier(ELTElement::Fire, ELTElement::Fire, ELTElement::None), 2.0f);
	TestEqual(TEXT("resistance"), ElementMultiplier(ELTElement::Fire, ELTElement::None, ELTElement::Fire), 0.5f);
	TestEqual(TEXT("no element"), ElementMultiplier(ELTElement::None, ELTElement::Fire, ELTElement::None), 1.0f);
	TestEqual(TEXT("neutral"), ElementMultiplier(ELTElement::Ice, ELTElement::Fire, ELTElement::Lightning), 1.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTTechniqueDamageTest, "LostTower.Combat.TechniqueDamage", LTTestM2::Flags)
bool FLTTechniqueDamageTest::RunTest(const FString& Parameters)
{
	using namespace LTCombatMath;
	TestEqual(TEXT("neutral"), TechniqueDamage(6, 3, 1.5f, 1.0f, false, 1.0f), 15);
	TestEqual(TEXT("weakness"), TechniqueDamage(6, 2, 1.5f, 2.0f, false, 1.0f), 32);
	TestEqual(TEXT("weakness defended"), TechniqueDamage(6, 2, 1.5f, 2.0f, true, 1.0f), 16);
	TestEqual(TEXT("resistance"), TechniqueDamage(6, 2, 1.5f, 0.5f, false, 1.0f), 8);
	TestEqual(TEXT("minimum"), TechniqueDamage(1, 50, 1.0f, 1.0f, false, 1.0f), 1);
	TestEqual(TEXT("matches physical"), TechniqueDamage(8, 3, 1.0f, 1.0f, false, 1.0f), PhysicalDamage(8, 3, false, 1.0f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTFleeChanceTest, "LostTower.Combat.FleeChance", LTTestM2::Flags)
bool FLTFleeChanceTest::RunTest(const FString& Parameters)
{
	using namespace LTCombatMath;
	TestEqual(TEXT("slower"), FleeChance(10, 12), 0.4f, 1e-4f);
	TestEqual(TEXT("equal"), FleeChance(10, 10), 0.5f, 1e-4f);
	TestEqual(TEXT("upper clamp"), FleeChance(30, 1), 0.95f, 1e-4f);
	TestEqual(TEXT("lower clamp"), FleeChance(1, 30), 0.2f, 1e-4f);
	return true;
}

// ---------------------------------------------------------------- Techniques (Task 3)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTTechniquesAvailableTest, "LostTower.Techniques.AvailableByLevel", LTTestM2::Flags)
bool FLTTechniquesAvailableTest::RunTest(const FString& Parameters)
{
	UDataTable* Table = NewObject<UDataTable>(GetTransientPackage());
	Table->RowStruct = FLTTechniqueRow::StaticStruct();
	Table->AddRow(TEXT("FireStorm"), LTTestM2::Technique(7));
	Table->AddRow(TEXT("Fireball"), LTTestM2::Technique(1));
	Table->AddRow(TEXT("PowerStrike"), LTTestM2::Technique(2));

	TestEqual(TEXT("level 1"), LTTestM2::JoinNames(LTTechniques::Available(*Table, 1)), FString(TEXT("Fireball")));
	TestEqual(TEXT("level 2"), LTTestM2::JoinNames(LTTechniques::Available(*Table, 2)), FString(TEXT("Fireball,PowerStrike")));
	TestEqual(TEXT("level 10"), LTTestM2::JoinNames(LTTechniques::Available(*Table, 10)), FString(TEXT("Fireball,PowerStrike,FireStorm")));
	return true;
}

// ---------------------------------------------------------------- Items (Task 3)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTItemsHealCappedTest, "LostTower.Items.HealCapped", LTTestM2::Flags)
bool FLTItemsHealCappedTest::RunTest(const FString& Parameters)
{
	FLTCombatStats S = LTTestM2::Stats(30, 40);
	TestEqual(TEXT("restored"), LTItems::Apply(S, LTTestM2::Item(ELTItemEffect::RestoreHP, 30)), 10);
	TestEqual(TEXT("hp"), S.HP, 40);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTItemsFullNoEffectTest, "LostTower.Items.FullHPNoEffect", LTTestM2::Flags)
bool FLTItemsFullNoEffectTest::RunTest(const FString& Parameters)
{
	FLTCombatStats S = LTTestM2::Stats(40, 40, 10, 10);
	TestEqual(TEXT("potion at full hp"), LTItems::Apply(S, LTTestM2::Item(ELTItemEffect::RestoreHP, 30)), 0);
	TestEqual(TEXT("ether at full mp"), LTItems::Apply(S, LTTestM2::Item(ELTItemEffect::RestoreMP, 15)), 0);
	TestEqual(TEXT("hp"), S.HP, 40);
	TestEqual(TEXT("mp"), S.MP, 10);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTItemsHealNotDeadTest, "LostTower.Items.HealNotDead", LTTestM2::Flags)
bool FLTItemsHealNotDeadTest::RunTest(const FString& Parameters)
{
	FLTCombatStats S = LTTestM2::Stats(0, 40);
	TestEqual(TEXT("restored"), LTItems::Apply(S, LTTestM2::Item(ELTItemEffect::RestoreHP, 30)), 0);
	TestEqual(TEXT("hp"), S.HP, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTItemsReviveOnlyDeadTest, "LostTower.Items.ReviveOnlyDead", LTTestM2::Flags)
bool FLTItemsReviveOnlyDeadTest::RunTest(const FString& Parameters)
{
	FLTCombatStats Dead = LTTestM2::Stats(0, 52);
	TestEqual(TEXT("revived amount"), LTItems::Apply(Dead, LTTestM2::Item(ELTItemEffect::Revive, 50)), 26);
	TestEqual(TEXT("revived hp"), Dead.HP, 26);

	FLTCombatStats Alive = LTTestM2::Stats(10, 52);
	TestEqual(TEXT("alive: no effect"), LTItems::Apply(Alive, LTTestM2::Item(ELTItemEffect::Revive, 50)), 0);
	TestEqual(TEXT("alive hp"), Alive.HP, 10);
	return true;
}

// ---------------------------------------------------------------- Combatant (Task 3)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTCombatantSpendMPTest, "LostTower.Combatant.SpendMP", LTTestM2::Flags)
bool FLTCombatantSpendMPTest::RunTest(const FString& Parameters)
{
	ULTCombatantComponent* C = NewObject<ULTCombatantComponent>(GetTransientPackage());
	C->Stats.MP = 10;
	C->Stats.MaxMP = 10;
	TestTrue(TEXT("spent"), C->SpendMP(3));
	TestEqual(TEXT("mp"), C->Stats.MP, 7);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTCombatantSpendMPInsufficientTest, "LostTower.Combatant.SpendMPInsufficient", LTTestM2::Flags)
bool FLTCombatantSpendMPInsufficientTest::RunTest(const FString& Parameters)
{
	ULTCombatantComponent* C = NewObject<ULTCombatantComponent>(GetTransientPackage());
	C->Stats.MP = 2;
	C->Stats.MaxMP = 10;
	TestFalse(TEXT("not spent"), C->SpendMP(3));
	TestEqual(TEXT("mp"), C->Stats.MP, 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTCombatantInitElementsTest, "LostTower.Combatant.InitElements", LTTestM2::Flags)
bool FLTCombatantInitElementsTest::RunTest(const FString& Parameters)
{
	FLTEnemyRow Row;
	Row.Stats.MaxHP = 10;
	Row.Weakness = ELTElement::Lightning;
	Row.Resistance = ELTElement::Ice;
	ULTCombatantComponent* C = NewObject<ULTCombatantComponent>(GetTransientPackage());
	C->InitFromEnemyRow(Row);
	TestTrue(TEXT("weakness"), C->Weakness == ELTElement::Lightning);
	TestTrue(TEXT("resistance"), C->Resistance == ELTElement::Ice);
	return true;
}

// ---------------------------------------------------------------- Inventory (Task 3)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTInventoryAddConsumeTest, "LostTower.Inventory.AddConsume", LTTestM2::Flags)
bool FLTInventoryAddConsumeTest::RunTest(const FString& Parameters)
{
	ULTInventoryComponent* Inv = NewObject<ULTInventoryComponent>(GetTransientPackage());
	Inv->AddItem(TEXT("Potion"), 2);
	TestEqual(TEXT("count after add"), Inv->GetCount(TEXT("Potion")), 2);
	TestTrue(TEXT("consume 1"), Inv->ConsumeItem(TEXT("Potion")));
	TestTrue(TEXT("consume 2"), Inv->ConsumeItem(TEXT("Potion")));
	TestFalse(TEXT("consume 3"), Inv->ConsumeItem(TEXT("Potion")));
	TestEqual(TEXT("count after consume"), Inv->GetCount(TEXT("Potion")), 0);
	TestEqual(TEXT("ids empty"), Inv->GetItemIds().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTInventoryIdsSortedTest, "LostTower.Inventory.IdsSorted", LTTestM2::Flags)
bool FLTInventoryIdsSortedTest::RunTest(const FString& Parameters)
{
	ULTInventoryComponent* Inv = NewObject<ULTInventoryComponent>(GetTransientPackage());
	Inv->AddItem(TEXT("Potion"), 1);
	Inv->AddItem(TEXT("Ether"), 1);
	Inv->AddItem(TEXT("Feather"), 0);
	TestEqual(TEXT("ids"), LTTestM2::JoinNames(Inv->GetItemIds()), FString(TEXT("Ether,Potion")));
	return true;
}

#endif
