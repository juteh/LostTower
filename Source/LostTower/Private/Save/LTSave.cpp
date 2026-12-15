#include "Save/LTSave.h"
#include "Combat/LTCombatantComponent.h"
#include "Combat/LTLeveling.h"
#include "Items/LTEquipmentComponent.h"
#include "Items/LTInventoryComponent.h"

void LTSave::CaptureHero(const ULTCombatantComponent& Combatant, const ULTInventoryComponent& Inventory,
	const ULTEquipmentComponent* Equipment, FLTHeroSave& Out)
{
	Out.Level = Combatant.Stats.Level;
	Out.Experience = Combatant.Stats.Experience;
	Out.HP = Combatant.Stats.HP;
	Out.MP = Combatant.Stats.MP;
	Out.Items = Inventory.Items;
	Out.Equipped = Equipment ? Equipment->Equipped : TMap<ELTEquipSlot, FName>();
}

void LTSave::ApplyHero(const FLTHeroSave& Save, ULTCombatantComponent& Combatant, ULTInventoryComponent& Inventory,
	ULTEquipmentComponent* Equipment, const UCurveTable& Growth)
{
	Inventory.Items = Save.Items;
	Inventory.OnInventoryChanged.Broadcast();

	LTLeveling::ApplyLevelStats(Combatant.Stats, Save.Level, Growth);
	if (Equipment)
	{
		Equipment->Equipped = Save.Equipped;
		Equipment->ResetAppliedBonusOn(Combatant);
	}
	Combatant.Stats.Experience = Save.Experience;
	Combatant.Stats.HP = FMath::Clamp(Save.HP, 1, Combatant.Stats.MaxHP);
	Combatant.Stats.MP = FMath::Clamp(Save.MP, 0, Combatant.Stats.MaxMP);
	if (Equipment)
	{
		Equipment->OnEquipmentChanged.Broadcast();
	}
	Combatant.BroadcastStats();
}

void LTSave::RestStats(FLTCombatStats& Stats)
{
	Stats.HP = Stats.MaxHP;
	Stats.MP = Stats.MaxMP;
}
