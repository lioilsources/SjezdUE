using UnrealBuildTool;

public class SjezdEditor : ModuleRules
{
	public SjezdEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "UnrealEd", "MaterialEditor", "ToolsetCore", "ToolsetRegistry", "MeshDescription", "StaticMeshDescription", "SjezdSim", "SjezdGame" });
		// the generators are not a public interface, only this module and the tests use them
		PrivateIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, "../SjezdGame/Private"));
	}
}
