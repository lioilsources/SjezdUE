// The engine sends crash reports and usage data by default; the project must switch both off (plan UR17).
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSjezdPrivacyTest, "Sjezd.Config.Privacy", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSjezdPrivacyTest::RunTest(const FString&)
{
	const auto IsOff = [this](const TCHAR* Section, const TCHAR* Key)
	{
		bool bOn = true;
		TestTrue(FString(Key) + TEXT(" is configured"), GConfig->GetBool(Section, Key, bOn, GEditorSettingsIni));
		TestFalse(Key, bOn);
	};
	IsOff(TEXT("/Script/UnrealEd.CrashReportsPrivacySettings"), TEXT("bSendUnattendedBugReports"));
	IsOff(TEXT("/Script/UnrealEd.AnalyticsPrivacySettings"), TEXT("bSendUsageData"));
	const IConsoleVariable* Mcp = IConsoleManager::Get().FindConsoleVariable(TEXT("ModelContextProtocol.EnableAnalytics"));
	if (TestNotNull(TEXT("MCP analytics switch exists"), Mcp))
	{
		TestFalse(TEXT("MCP analytics"), Mcp->GetBool());
	}
	return true;
}

#endif
