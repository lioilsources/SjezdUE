#include "Mcp/SjezdToolset.h"
#include "Misc/CoreDelegates.h"
#include "Modules/ModuleManager.h"
#include "ToolsetRegistry/UToolsetRegistry.h"

class FSjezdEditorModule : public IModuleInterface
{
	// The module loads early so that commandlets are found; the toolset registry exists only after engine init.
	virtual void StartupModule() override
	{
		FCoreDelegates::GetOnPostEngineInit().AddLambda([] { UToolsetRegistry::RegisterToolsetClass(USjezdToolset::StaticClass()); });
	}
	virtual void ShutdownModule() override
	{
		if (UObjectInitialized() && UToolsetRegistry::IsAvailable())
		{
			UToolsetRegistry::UnregisterToolsetClass(USjezdToolset::StaticClass());
		}
	}
};

IMPLEMENT_MODULE(FSjezdEditorModule, SjezdEditor)
