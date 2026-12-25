using UnrealBuildTool;

public class SjezdGame : ModuleRules
{
	public SjezdGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "Json", "SjezdSim" });
	}
}
