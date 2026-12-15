#include "Combat/LTLeveling.h"
#include "Engine/CurveTable.h"

DEFINE_LOG_CATEGORY_STATIC(LogLTLeveling, Log, All);

namespace LTLeveling
{
	namespace
	{
		const FName XPTotalRow(TEXT("XPTotal"));

		int32 CurveValue(const UCurveTable& Growth, const TCHAR* Row, int32 Level)
		{
			const FRealCurve* Curve = Growth.FindCurve(FName(Row), TEXT("LTLeveling"));
			return Curve ? FMath::RoundToInt(Curve->Eval(static_cast<float>(Level))) : 0;
		}

		/** Setzt Level und Attribute, ohne HP/MP zu verändern. */
		void SetLevelAttributes(FLTCombatStats& Stats, int32 Level, const UCurveTable& Growth)
		{
			Stats.Level = Level;
			Stats.MaxHP = CurveValue(Growth, TEXT("MaxHP"), Level);
			Stats.MaxMP = CurveValue(Growth, TEXT("MaxMP"), Level);
			Stats.Strength = CurveValue(Growth, TEXT("Strength"), Level);
			Stats.Magic = CurveValue(Growth, TEXT("Magic"), Level);
			Stats.Defense = CurveValue(Growth, TEXT("Defense"), Level);
			Stats.Speed = CurveValue(Growth, TEXT("Speed"), Level);
		}
	}

	void ApplyLevelStats(FLTCombatStats& Stats, int32 Level, const UCurveTable& Growth)
	{
		SetLevelAttributes(Stats, FMath::Clamp(Level, 1, MaxLevel), Growth);
		Stats.HP = Stats.MaxHP;
		Stats.MP = Stats.MaxMP;
	}

	int32 AddExperience(FLTCombatStats& Stats, int32 Amount, const UCurveTable& Growth)
	{
		Stats.Experience += FMath::Max(Amount, 0);
		if (!Growth.FindCurve(XPTotalRow, TEXT("LTLeveling"), false))
		{
			// Ohne Schwellen wäre jede Schwelle 0 → sofort Maximal-Level.
			UE_LOG(LogLTLeveling, Warning, TEXT("AddExperience: curve table %s has no row '%s', no level-up."),
				*Growth.GetName(), *XPTotalRow.ToString());
			return 0;
		}
		const int32 MaxExperience = CurveValue(Growth, TEXT("XPTotal"), MaxLevel);

		int32 LevelsGained = 0;
		while (Stats.Level < MaxLevel && Stats.Experience >= CurveValue(Growth, TEXT("XPTotal"), Stats.Level + 1))
		{
			const int32 OldMaxHP = Stats.MaxHP;
			const int32 OldMaxMP = Stats.MaxMP;
			SetLevelAttributes(Stats, Stats.Level + 1, Growth);
			Stats.HP += Stats.MaxHP - OldMaxHP;
			Stats.MP += Stats.MaxMP - OldMaxMP;
			++LevelsGained;
		}

		if (Stats.Level >= MaxLevel)
		{
			Stats.Experience = FMath::Min(Stats.Experience, MaxExperience);
		}
		return LevelsGained;
	}
}
