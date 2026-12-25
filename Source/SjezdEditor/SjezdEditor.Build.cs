using UnrealBuildTool;

public class SjezdEditor : ModuleRules
{
	public SjezdEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "UnrealEd", "MaterialEditor", "ToolsetCore", "ToolsetRegistry", "SjezdSim", "SjezdGame" });
	}
}
