using UnrealBuildTool;

public class SjezdSim : ModuleRules
{
	public SjezdSim(ReadOnlyTargetRules Target) : base(Target)
	{
		// Core is only for the IMPLEMENT_MODULE macro in SjezdSimModule.cpp
		PrivateDependencyModuleNames.Add("Core");
		// precise FP needs the module's own PCH (plan ch. 8)
		PCHUsage = PCHUsageMode.NoSharedPCHs;
		PrivatePCHHeaderFile = "Private/SjezdSimPCH.h";
		FPSemantics = FPSemanticsMode.Precise;
	}
}
