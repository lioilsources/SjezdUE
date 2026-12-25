// The 18 golden runs inside the engine (plan ch. 8, U2).
#include "Dom/JsonObject.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#include "SjezdSim/Const.h"
#include "SjezdSim/Run.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	/** Start of the golden crash text for each kind, as written by refsim. */
	const TCHAR* CrashPrefix(sjezd::CrashKind Kind)
	{
		switch (Kind)
		{
		case sjezd::CrashKind::Net: return TEXT("sit ");
		case sjezd::CrashKind::Landing: return TEXT("dopad ");
		case sjezd::CrashKind::Flip: return TEXT("prevraceni ");
		case sjezd::CrashKind::Wall: return TEXT("naraz s=");
		case sjezd::CrashKind::InnerWall: return TEXT("naraz vnitrni ");
		case sjezd::CrashKind::WallFall: return TEXT("pad ze steny ");
		default: return TEXT("");
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSjezdSimGoldenTest, "Sjezd.Sim.Golden",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FSjezdSimGoldenTest::RunTest(const FString&)
{
	FString Text;
	TSharedPtr<FJsonObject> Golden;
	if (!TestTrue(TEXT("golden file loads"), FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Spec/ref/sjezd_golden.json"))))
		|| !TestTrue(TEXT("golden file parses"), FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Golden) && Golden.IsValid()))
	{
		return false;
	}
	TestEqual(TEXT("number of golden runs"), Golden->Values.Num(), sjezd::GOLDEN_RUNS);

	const sjezd::Piste Piste;
	const sjezd::Trough Trough;
	for (int32 I = 0; I < sjezd::GOLDEN_RUNS; ++I)
	{
		const sjezd::RunResult Run = sjezd::run_golden(I, Piste, Trough);
		const FString Name = ANSI_TO_TCHAR(Run.name);
		const TSharedPtr<FJsonObject>* Want = nullptr;
		if (!TestTrue(Name + TEXT(" is in the golden file"), Golden->TryGetObjectField(Name, Want)))
		{
			continue;
		}
		const FJsonObject& W = **Want;
		// tolerances of spec ch. 16.1; the extra 0.0005 and 0.05 cover rounding in the file
		const auto Near = [&](const TCHAR* What, double Got, const TCHAR* Field, double Tol)
		{
			TestNearlyEqual(Name + TEXT(" ") + What, Got, W.GetNumberField(Field), Tol);
		};
		const auto Common = [&](const auto& St, double Time, double Speed)
		{
			TestEqual(Name + TEXT(" finished"), St.finished, W.GetBoolField(TEXT("finished")));
			FString Crash;
			W.TryGetStringField(TEXT("crash"), Crash);
			TestEqual(Name + TEXT(" crashed"), St.crash.kind != sjezd::CrashKind::None, !Crash.IsEmpty());
			if (!Crash.IsEmpty())
			{
				TestTrue(Name + TEXT(" crash kind: ") + Crash, Crash.StartsWith(CrashPrefix(St.crash.kind)));
				FString Place;
				if (Crash.Split(TEXT("s="), nullptr, &Place))
				{
					TestNearlyEqual(Name + TEXT(" crash place"), St.crash.s, FCString::Atod(*Place), 5.5);
				}
			}
			Near(TEXT("time"), Time, TEXT("time"), 0.0205);
			Near(TEXT("vmax"), St.vmax * 3.6, TEXT("vmax"), 0.35);
			Near(TEXT("v_fin"), Speed * 3.6, TEXT("v_fin"), 0.35);
			Near(TEXT("gmax"), St.gmax, TEXT("gmax"), 0.035);
			const TArray<TSharedPtr<FJsonValue>>& Splits = W.GetArrayField(TEXT("splits"));
			if (TestEqual(Name + TEXT(" split count"), St.n_splits, Splits.Num()))
			{
				for (int32 K = 0; K < Splits.Num(); ++K)
				{
					TestNearlyEqual(Name + TEXT(" split"), St.splits[K], Splits[K]->AsNumber(), 0.025);
				}
			}
		};
		if (Run.ski)
		{
			const sjezd::SkiState& St = Run.skiState;
			Common(St, St.t, St.v);
			TestEqual(Name + TEXT(" missed"), St.missed, static_cast<int32>(W.GetIntegerField(TEXT("missed"))));
			const TArray<TSharedPtr<FJsonValue>>& Jumps = W.GetArrayField(TEXT("jumps"));
			if (TestEqual(Name + TEXT(" jump count"), St.n_jumps, Jumps.Num()))
			{
				for (int32 K = 0; K < Jumps.Num(); ++K)
				{
					TestNearlyEqual(Name + TEXT(" jump length"), St.jumps[K].length, Jumps[K]->AsObject()->GetNumberField(TEXT("length")), 0.55);
				}
			}
		}
		else
		{
			const sjezd::SledState& St = Run.sledState;
			Common(St, St.t - St.t_clock, St.vs);
			TestEqual(Name + TEXT(" hits"), St.hits, static_cast<int32>(W.GetIntegerField(TEXT("hits"))));
			TestEqual(Name + TEXT(" lip_hits"), St.lip_hits, static_cast<int32>(W.GetIntegerField(TEXT("lip_hits"))));
			Near(TEXT("v_clock"), St.v_clock * 3.6, TEXT("v_clock"), 0.35);
			Near(TEXT("beta_max"), St.beta_max / sjezd::D2R, TEXT("beta_max"), 0.55);
		}
		// `sjezdue ue test` compares these lines with `simcli --hash`
		UE_LOG(LogTemp, Display, TEXT("SjezdHash %s %016llx"), *Name, static_cast<unsigned long long>(sjezd::fingerprint(Run)));
	}
	return true;
}

#endif
