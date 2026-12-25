using UnrealBuildTool;

public class SjezdUETarget : TargetRules
{
	public SjezdUETarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new[] { "SjezdSim", "SjezdGame" });
	}
}
