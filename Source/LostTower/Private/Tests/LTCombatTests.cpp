#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Combat/LTCombatMath.h"
#include "Combat/LTTurnQueue.h"
#include "Combat/LTLeveling.h"
#include "Combat/LTCombatantComponent.h"
#include "Combat/LTBattleManager.h"
#include "Tests/LTTestDiedListener.h"
#include "Engine/CurveTable.h"

namespace LTTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FString Join(const TArray<int32>& Values)
	{
		return FString::JoinBy(Values, TEXT(","), [](int32 V) { return FString::FromInt(V); });
	}

	bool ExpectSequence(FAutomationTestBase& Test, const TCHAR* What, const TArray<int32>& Actual, const TArray<int32>& Expected)
	{
		const bool bEqual = Actual == Expected;
		Test.TestTrue(FString::Printf(TEXT("%s: expected [%s], got [%s]"), What, *Join(Expected), *Join(Actual)), bEqual);
		return bEqual;
	}

	const TCHAR* HeroGrowthCSV =
		TEXT("Name,1,2,3,4,5,6,7,8,9,10\n")
		TEXT("XPTotal,0,20,50,100,170,260,380,530,720,950\n")
		TEXT("MaxHP,40,52,65,79,94,110,127,145,164,184\n")
		TEXT("MaxMP,10,13,16,20,24,28,33,38,43,50\n")
		TEXT("Strength,8,10,12,14,16,18,21,24,27,30\n")
		TEXT("Magic,6,8,10,12,14,17,20,23,26,30\n")
		TEXT("Defense,4,5,6,8,9,11,12,14,16,18\n")
		TEXT("Speed,10,11,11,12,13,13,14,15,15,16\n");

	UCurveTable* MakeHeroGrowth()
	{
		UCurveTable* Table = NewObject<UCurveTable>(GetTransientPackage());
		Table->CreateTableFromCSVString(HeroGrowthCSV, ERichCurveInterpMode::RCIM_Constant);
		return Table;
	}

	FLTCombatStats WithHP(int32 HP)
	{
		FLTCombatStats S;
		S.MaxHP = FMath::Max(HP, 1);
		S.HP = HP;
		return S;
	}

	FLTEnemyRow CrabRow()
	{
		FLTEnemyRow Row;
		Row.DisplayName = FText::FromString(TEXT("Riesenkrabbe"));
		Row.Stats.MaxHP = 18;
		Row.Stats.HP = 18;
		Row.Stats.Strength = 7;
		Row.Stats.Defense = 3;
		Row.Stats.Speed = 6;
		Row.ExperienceReward = 8;
		return Row;
	}

	ULTCombatantComponent* MakeCombatant(int32 HP)
	{
		ULTCombatantComponent* C = NewObject<ULTCombatantComponent>(GetTransientPackage());
		C->Stats.MaxHP = HP;
		C->Stats.HP = HP;
		return C;
	}
}

// ---------------------------------------------------------------- Smoke

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTSmokeTest, "LostTower.Smoke", LTTest::Flags)
bool FLTSmokeTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("runs"), true);
	return true;
}

// ---------------------------------------------------------------- Combat math (Task 3)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTPhysicalDamageTest, "LostTower.Combat.PhysicalDamage", LTTest::Flags)
bool FLTPhysicalDamageTest::RunTest(const FString& Parameters)
{
	using namespace LTCombatMath;
	TestEqual(TEXT("basic"), PhysicalDamage(8, 3, false, 1.0f), 13);
	TestEqual(TEXT("defending"), PhysicalDamage(8, 3, true, 1.0f), 7);
	TestEqual(TEXT("minimum 1"), PhysicalDamage(2, 10, false, 1.0f), 1);
	TestEqual(TEXT("variance+"), PhysicalDamage(10, 0, false, 1.1f), 22);
	TestEqual(TEXT("variance-"), PhysicalDamage(10, 0, false, 0.9f), 18);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTRollVarianceTest, "LostTower.Combat.RollVariance", LTTest::Flags)
bool FLTRollVarianceTest::RunTest(const FString& Parameters)
{
	FRandomStream Stream(42);
	for (int32 i = 0; i < 1000; ++i)
	{
		const float V = LTCombatMath::RollVariance(Stream);
		if (V < 0.9f || V > 1.1f)
		{
			AddError(FString::Printf(TEXT("roll %d out of range: %f"), i, V));
			return false;
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTEvaluateOutcomeTest, "LostTower.Combat.EvaluateOutcome", LTTest::Flags)
bool FLTEvaluateOutcomeTest::RunTest(const FString& Parameters)
{
	using namespace LTTest;
	using LTCombatMath::EvaluateOutcome;
	TestTrue(TEXT("ongoing"), EvaluateOutcome({ WithHP(5) }, { WithHP(0), WithHP(3) }) == ELTBattleOutcome::Ongoing);
	TestTrue(TEXT("victory"), EvaluateOutcome({ WithHP(5) }, { WithHP(0), WithHP(0) }) == ELTBattleOutcome::Victory);
	TestTrue(TEXT("defeat"), EvaluateOutcome({ WithHP(0) }, { WithHP(0), WithHP(3) }) == ELTBattleOutcome::Defeat);
	TestTrue(TEXT("defeat wins tie"), EvaluateOutcome({ WithHP(0) }, { WithHP(0), WithHP(0) }) == ELTBattleOutcome::Defeat);
	return true;
}

// ---------------------------------------------------------------- Turn queue (Task 4)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTTurnQueueFasterTest, "LostTower.Combat.TurnQueue.FasterActsMoreOften", LTTest::Flags)
bool FLTTurnQueueFasterTest::RunTest(const FString& Parameters)
{
	FLTTurnQueue Q;
	Q.Add(0, 10);
	Q.Add(1, 20);
	const TArray<int32> Expected = { 1, 1, 0, 1, 1, 0 };
	LTTest::ExpectSequence(*this, TEXT("preview"), Q.Preview(6), Expected);

	TArray<int32> Popped;
	for (int32 i = 0; i < 6; ++i)
	{
		Popped.Add(Q.PopNext());
	}
	LTTest::ExpectSequence(*this, TEXT("popped"), Popped, Expected);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTTurnQueueTieTest, "LostTower.Combat.TurnQueue.TieBreaksBySmallerId", LTTest::Flags)
bool FLTTurnQueueTieTest::RunTest(const FString& Parameters)
{
	FLTTurnQueue Q;
	Q.Add(1, 10);
	Q.Add(0, 10);
	LTTest::ExpectSequence(*this, TEXT("preview"), Q.Preview(4), { 0, 1, 0, 1 });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTTurnQueueRemoveTest, "LostTower.Combat.TurnQueue.RemoveDropsFromPreview", LTTest::Flags)
bool FLTTurnQueueRemoveTest::RunTest(const FString& Parameters)
{
	FLTTurnQueue Q;
	Q.Add(0, 10);
	Q.Add(1, 20);
	Q.Add(2, 15);
	Q.Remove(1);
	const TArray<int32> Preview = Q.Preview(4);
	TestEqual(TEXT("preview length"), Preview.Num(), 4);
	TestFalse(TEXT("removed id absent"), Preview.Contains(1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTTurnQueueEmptyTest, "LostTower.Combat.TurnQueue.EmptyReturnsNone", LTTest::Flags)
bool FLTTurnQueueEmptyTest::RunTest(const FString& Parameters)
{
	FLTTurnQueue Q;
	TestEqual(TEXT("pop"), Q.PopNext(), (int32)INDEX_NONE);
	TestEqual(TEXT("preview"), Q.Preview(3).Num(), 0);
	return true;
}

// ---------------------------------------------------------------- Leveling (Task 5)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTLevelApply1Test, "LostTower.Leveling.ApplyLevel1", LTTest::Flags)
bool FLTLevelApply1Test::RunTest(const FString& Parameters)
{
	UCurveTable* Growth = LTTest::MakeHeroGrowth();
	FLTCombatStats S;
	LTLeveling::ApplyLevelStats(S, 1, *Growth);
	TestEqual(TEXT("level"), S.Level, 1);
	TestEqual(TEXT("maxhp"), S.MaxHP, 40);
	TestEqual(TEXT("hp"), S.HP, 40);
	TestEqual(TEXT("mp"), S.MP, 10);
	TestEqual(TEXT("strength"), S.Strength, 8);
	TestEqual(TEXT("speed"), S.Speed, 10);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTLevelSingleTest, "LostTower.Leveling.SingleLevelUp", LTTest::Flags)
bool FLTLevelSingleTest::RunTest(const FString& Parameters)
{
	UCurveTable* Growth = LTTest::MakeHeroGrowth();
	FLTCombatStats S;
	LTLeveling::ApplyLevelStats(S, 1, *Growth);
	TestEqual(TEXT("levels gained"), LTLeveling::AddExperience(S, 20, *Growth), 1);
	TestEqual(TEXT("level"), S.Level, 2);
	TestEqual(TEXT("maxhp"), S.MaxHP, 52);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTLevelKeepsDamageTest, "LostTower.Leveling.KeepsDamage", LTTest::Flags)
bool FLTLevelKeepsDamageTest::RunTest(const FString& Parameters)
{
	UCurveTable* Growth = LTTest::MakeHeroGrowth();
	FLTCombatStats S;
	LTLeveling::ApplyLevelStats(S, 1, *Growth);
	S.HP = 30;
	LTLeveling::AddExperience(S, 20, *Growth);
	TestEqual(TEXT("hp"), S.HP, 42);
	TestEqual(TEXT("maxhp"), S.MaxHP, 52);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTLevelMultiTest, "LostTower.Leveling.MultiLevelUp", LTTest::Flags)
bool FLTLevelMultiTest::RunTest(const FString& Parameters)
{
	UCurveTable* Growth = LTTest::MakeHeroGrowth();
	FLTCombatStats S;
	LTLeveling::ApplyLevelStats(S, 1, *Growth);
	TestEqual(TEXT("levels gained"), LTLeveling::AddExperience(S, 100, *Growth), 3);
	TestEqual(TEXT("level"), S.Level, 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTLevelCapTest, "LostTower.Leveling.CapAtMax", LTTest::Flags)
bool FLTLevelCapTest::RunTest(const FString& Parameters)
{
	UCurveTable* Growth = LTTest::MakeHeroGrowth();
	FLTCombatStats S;
	LTLeveling::ApplyLevelStats(S, 9, *Growth);
	S.Experience = 720;
	TestEqual(TEXT("levels gained to cap"), LTLeveling::AddExperience(S, 5000, *Growth), 1);
	TestEqual(TEXT("level"), S.Level, 10);
	TestEqual(TEXT("experience capped"), S.Experience, 950);
	TestEqual(TEXT("no gain at cap"), LTLeveling::AddExperience(S, 100, *Growth), 0);
	TestEqual(TEXT("experience still capped"), S.Experience, 950);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTLevelBelowTest, "LostTower.Leveling.BelowThreshold", LTTest::Flags)
bool FLTLevelBelowTest::RunTest(const FString& Parameters)
{
	UCurveTable* Growth = LTTest::MakeHeroGrowth();
	FLTCombatStats S;
	LTLeveling::ApplyLevelStats(S, 1, *Growth);
	TestEqual(TEXT("levels gained"), LTLeveling::AddExperience(S, 19, *Growth), 0);
	TestEqual(TEXT("experience"), S.Experience, 19);
	TestEqual(TEXT("level"), S.Level, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTLevelMissingXPRowTest, "LostTower.Leveling.MissingXPRowNoLevelUp", LTTest::Flags)
bool FLTLevelMissingXPRowTest::RunTest(const FString& Parameters)
{
	UCurveTable* Growth = NewObject<UCurveTable>(GetTransientPackage());
	Growth->CreateTableFromCSVString(
		TEXT("Name,1,2,3\n")
		TEXT("MaxHP,40,52,65\n")
		TEXT("MaxMP,10,13,16\n")
		TEXT("Strength,8,10,12\n")
		TEXT("Magic,6,8,10\n")
		TEXT("Defense,4,5,6\n")
		TEXT("Speed,10,11,11\n"),
		ERichCurveInterpMode::RCIM_Constant);
	FLTCombatStats S;
	LTLeveling::ApplyLevelStats(S, 1, *Growth);
	TestEqual(TEXT("levels gained"), LTLeveling::AddExperience(S, 5, *Growth), 0);
	TestEqual(TEXT("level"), S.Level, 1);
	TestEqual(TEXT("experience still counted"), S.Experience, 5);
	return true;
}

// ---------------------------------------------------------------- Combatant (Task 6)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTCombatantDamageTest, "LostTower.Combatant.ReceiveDamage", LTTest::Flags)
bool FLTCombatantDamageTest::RunTest(const FString& Parameters)
{
	ULTCombatantComponent* C = LTTest::MakeCombatant(10);
	TestEqual(TEXT("dealt"), C->ReceiveDamage(4), 4);
	TestEqual(TEXT("hp"), C->Stats.HP, 6);
	TestTrue(TEXT("alive"), C->IsAlive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTCombatantOverkillTest, "LostTower.Combatant.Overkill", LTTest::Flags)
bool FLTCombatantOverkillTest::RunTest(const FString& Parameters)
{
	ULTCombatantComponent* C = LTTest::MakeCombatant(3);
	TestEqual(TEXT("dealt"), C->ReceiveDamage(10), 3);
	TestEqual(TEXT("hp"), C->Stats.HP, 0);
	TestFalse(TEXT("alive"), C->IsAlive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTCombatantDiedOnceTest, "LostTower.Combatant.DiedOnce", LTTest::Flags)
bool FLTCombatantDiedOnceTest::RunTest(const FString& Parameters)
{
	ULTCombatantComponent* C = LTTest::MakeCombatant(5);
	ULTTestDiedListener* Listener = NewObject<ULTTestDiedListener>(GetTransientPackage());
	C->OnDied.AddDynamic(Listener, &ULTTestDiedListener::HandleDied);
	C->ReceiveDamage(10);
	C->ReceiveDamage(10);
	TestEqual(TEXT("died broadcasts"), Listener->Count, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTCombatantInitRowTest, "LostTower.Combatant.InitFromRow", LTTest::Flags)
bool FLTCombatantInitRowTest::RunTest(const FString& Parameters)
{
	ULTCombatantComponent* C = NewObject<ULTCombatantComponent>(GetTransientPackage());
	C->InitFromEnemyRow(LTTest::CrabRow());
	TestEqual(TEXT("hp"), C->Stats.HP, 18);
	TestEqual(TEXT("maxhp"), C->Stats.MaxHP, 18);
	TestEqual(TEXT("xp reward"), C->ExperienceReward, 8);
	TestEqual(TEXT("name"), C->DisplayName.ToString(), FString(TEXT("Riesenkrabbe")));
	return true;
}

// ---------------------------------------------------------------- Battle (Task 7)

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLTBattleExperienceTest, "LostTower.Battle.ExperienceOnVictory", LTTest::Flags)
bool FLTBattleExperienceTest::RunTest(const FString& Parameters)
{
	ULTCombatantComponent* Crab = LTTest::MakeCombatant(18);
	Crab->ExperienceReward = 8;
	ULTCombatantComponent* Goblin = LTTest::MakeCombatant(14);
	Goblin->ExperienceReward = 7;
	TestEqual(TEXT("sum"), ALTBattleManager::SumExperience({ Crab, Goblin }), 15);
	return true;
}

#endif
