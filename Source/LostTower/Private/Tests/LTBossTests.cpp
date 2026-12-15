#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Combat/LTCombatMath.h"
#include "Combat/LTCombatantComponent.h"

namespace LTTestM4a
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FLTEnemyRow BossRow()
	{
		FLTEnemyRow Row;
		Row.Stats.MaxHP = 100;
		Row.Stats.Strength = 20;
		Row.Weakness = ELTElement::Ice;
		Row.Resistance = ELTElement::Fire;
		Row.SpecialChance = 0.5f;
		Row.ChargeMultiplier = 2.f;
		Row.EnrageThreshold = 0.5f;
		Row.EnrageStrengthBonus = 0.3f;
		Row.EnrageSpecialChance = 0.6f;
		Row.EnrageWeakness = ELTElement::Fire;
		Row.EnrageResistance = ELTElement::Ice;
		return Row;
	}

	ULTCombatantComponent* Make(const FLTEnemyRow& Row)
	{
		ULTCombatantComponent* C = NewObject<ULTCombatantComponent>(GetTransientPackage());
		C->InitFromEnemyRow(Row);
		return C;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTBossChooseActionTest, "LostTower.Boss.ChooseAction", LTTestM4a::Flags)
bool FLTBossChooseActionTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("below chance"), LTCombatMath::ChooseEnemyAction(0.3f, 0.29f) == ELTEnemyAction::Charge);
	TestTrue(TEXT("at chance"), LTCombatMath::ChooseEnemyAction(0.3f, 0.3f) == ELTEnemyAction::Attack);
	TestTrue(TEXT("zero chance"), LTCombatMath::ChooseEnemyAction(0.f, 0.f) == ELTEnemyAction::Attack);
	TestTrue(TEXT("full chance"), LTCombatMath::ChooseEnemyAction(1.f, 0.99f) == ELTEnemyAction::Charge);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTBossChargedDamageTest, "LostTower.Boss.ChargedDamage", LTTestM4a::Flags)
bool FLTBossChargedDamageTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("x2"), LTCombatMath::ChargedDamage(10, 2.f), 20);
	TestEqual(TEXT("x1.5 rounds"), LTCombatMath::ChargedDamage(5, 1.5f), 8);
	TestEqual(TEXT("min 1"), LTCombatMath::ChargedDamage(0, 2.f), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTBossChargeCycleTest, "LostTower.Boss.ChargeCycle", LTTestM4a::Flags)
bool FLTBossChargeCycleTest::RunTest(const FString& Parameters)
{
	ULTCombatantComponent* C = LTTestM4a::Make(LTTestM4a::BossRow());
	TestTrue(TEXT("charge"), C->NextEnemyAction(0.1f) == ELTEnemyAction::Charge);
	TestTrue(TEXT("charging"), C->bCharging);
	TestTrue(TEXT("strike"), C->NextEnemyAction(0.1f) == ELTEnemyAction::ChargedStrike);
	TestFalse(TEXT("not charging"), C->bCharging);
	TestTrue(TEXT("attack"), C->NextEnemyAction(0.9f) == ELTEnemyAction::Attack);
	TestEqual(TEXT("multiplier"), C->GetChargeMultiplier(), 2.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTBossNoSpecialTest, "LostTower.Boss.NoSpecialNeverCharges", LTTestM4a::Flags)
bool FLTBossNoSpecialTest::RunTest(const FString& Parameters)
{
	FLTEnemyRow Row;
	Row.Stats.MaxHP = 10;
	ULTCombatantComponent* C = LTTestM4a::Make(Row);
	TestTrue(TEXT("0.0"), C->NextEnemyAction(0.f) == ELTEnemyAction::Attack);
	TestTrue(TEXT("0.5"), C->NextEnemyAction(0.5f) == ELTEnemyAction::Attack);
	TestTrue(TEXT("0.999"), C->NextEnemyAction(0.999f) == ELTEnemyAction::Attack);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTBossEnrageOnceTest, "LostTower.Boss.EnrageOnce", LTTestM4a::Flags)
bool FLTBossEnrageOnceTest::RunTest(const FString& Parameters)
{
	ULTCombatantComponent* C = LTTestM4a::Make(LTTestM4a::BossRow());
	C->Stats.HP = 51;
	TestFalse(TEXT("above threshold"), C->TryEnrage());
	C->Stats.HP = 50;
	TestTrue(TEXT("at threshold"), C->TryEnrage());
	TestTrue(TEXT("enraged"), C->bEnraged);
	TestEqual(TEXT("strength"), C->Stats.Strength, 26);
	TestTrue(TEXT("weakness"), C->Weakness == ELTElement::Fire);
	TestTrue(TEXT("resistance"), C->Resistance == ELTElement::Ice);
	TestFalse(TEXT("only once"), C->TryEnrage());
	TestEqual(TEXT("strength unchanged"), C->Stats.Strength, 26);
	TestTrue(TEXT("enrage chance"), C->NextEnemyAction(0.55f) == ELTEnemyAction::Charge);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTBossEnrageDisabledTest, "LostTower.Boss.EnrageNotWhenDeadOrDisabled", LTTestM4a::Flags)
bool FLTBossEnrageDisabledTest::RunTest(const FString& Parameters)
{
	ULTCombatantComponent* Dead = LTTestM4a::Make(LTTestM4a::BossRow());
	Dead->Stats.HP = 0;
	TestFalse(TEXT("dead"), Dead->TryEnrage());

	FLTEnemyRow Row = LTTestM4a::BossRow();
	Row.EnrageThreshold = 0.f;
	ULTCombatantComponent* NoRage = LTTestM4a::Make(Row);
	NoRage->Stats.HP = 1;
	TestFalse(TEXT("disabled"), NoRage->TryEnrage());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTBossChargeSurvivesEnrageTest, "LostTower.Boss.ChargeSurvivesEnrage", LTTestM4a::Flags)
bool FLTBossChargeSurvivesEnrageTest::RunTest(const FString& Parameters)
{
	ULTCombatantComponent* C = LTTestM4a::Make(LTTestM4a::BossRow());
	TestTrue(TEXT("charge"), C->NextEnemyAction(0.f) == ELTEnemyAction::Charge);
	C->Stats.HP = 50;
	TestTrue(TEXT("enrage"), C->TryEnrage());
	TestTrue(TEXT("strike"), C->NextEnemyAction(0.99f) == ELTEnemyAction::ChargedStrike);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTBossInitResetsTest, "LostTower.Boss.InitResetsState", LTTestM4a::Flags)
bool FLTBossInitResetsTest::RunTest(const FString& Parameters)
{
	ULTCombatantComponent* C = LTTestM4a::Make(LTTestM4a::BossRow());
	C->NextEnemyAction(0.f);
	C->Stats.HP = 10;
	C->TryEnrage();
	C->InitFromEnemyRow(LTTestM4a::BossRow());
	TestFalse(TEXT("charging reset"), C->bCharging);
	TestFalse(TEXT("enraged reset"), C->bEnraged);
	TestEqual(TEXT("strength reset"), C->Stats.Strength, 20);
	return true;
}

#endif
