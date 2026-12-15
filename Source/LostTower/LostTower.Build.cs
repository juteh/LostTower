using System.IO;
using UnrealBuildTool;

public class LostTower : ModuleRules
{
	public LostTower(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Includes are written as "<Domain>/<File>.h" (e.g. "Combat/LTBattleManager.h"),
		// resolved from Public/ (headers) and Private/ (module-internal, e.g. "Tests/...").
		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public"));
		PrivateIncludePaths.Add(Path.Combine(ModuleDirectory, "Private"));

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "UMG", "AIModule", "NavigationSystem", "GameplayTasks" });
	}
}
