// Baked geometry matches the generators; the ride sound follows the simulation (plan ch. 10.3, 12).
#include "Gen/SjezdScenery.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Play/SjezdRun.h"
#include "SjezdSim/Spec.gen.h"
#include "Sound/SjezdDsp.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SjezdWowTestDetail
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	struct FHeard
	{
		double Rms = 0.0, Peak = 0.0, Crossings = 0.0; // crossings of zero per second, grows with the pitch
	};

	/** The last second of a ride that keeps one state for a second and a half. */
	FHeard Listen(const FSjezdSoundState& State)
	{
		constexpr int32 Rate = 48000;
		FSjezdDsp Dsp(Rate);
		Dsp.Set(State);
		TArray<float> Out;
		Out.SetNumZeroed(2 * Rate);
		Dsp.Render(Out.GetData(), Rate / 2);
		Dsp.Render(Out.GetData(), Rate);
		FHeard H;
		for (int32 I = 0; I < Rate; ++I)
		{
			const double X = Out[2 * I];
			H.Rms += X * X / Rate;
			H.Peak = FMath::Max(H.Peak, FMath::IsFinite(X) ? FMath::Abs(X) : UE_BIG_NUMBER);
			H.Crossings += I > 0 && X * Out[2 * I - 2] < 0.0;
		}
		H.Rms = FMath::Sqrt(H.Rms);
		return H;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSjezdStampTest, "Sjezd.Gen.Stamp", SjezdWowTestDetail::Flags)
bool FSjezdStampTest::RunTest(const FString&)
{
	FString Stamp;
	TestTrue(TEXT("stamp exists"), FFileHelper::LoadFileToString(Stamp, *(FPaths::ProjectContentDir() / TEXT("Generated/STAMP.json"))));
	TestTrue(TEXT("baked from this specification"), Stamp.Contains(ANSI_TO_TCHAR(sjezd::SPEC_ID)));
	TestTrue(TEXT("baked from these generators, otherwise run sjezdue ue bake"), Stamp.Contains(FString::Printf(TEXT("%08x"), SjezdGen::Fingerprint())));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSjezdTreesTest, "Sjezd.Gen.NothingOnThePiste", SjezdWowTestDetail::Flags)
bool FSjezdTreesTest::RunTest(const FString&)
{
	const sjezd::Piste& Piste = FSjezdTracks::Get().Piste;
	int32 Trees = 0;
	double Closest = UE_BIG_NUMBER;
	for (const FSjezdProp& P : SjezdGen::BuildPisteScenery(Piste))
	{
		if (!P.Name.StartsWith(TEXT("Strom"))) continue;
		Trees += P.At.Num();
		for (double S = 0.0; S < Piste.frame.length(); S += 2.0)
		{
			const sjezd::FrameSample A = Piste.frame.sample(S);
			const FVector2D Axis(A.x * 100.0, -A.z * 100.0);
			const double Half = Piste.frame.prop(sjezd::Prop::W, S) / 2.0;
			for (const FTransform& T : P.At) Closest = FMath::Min(Closest, FVector2D::Distance(FVector2D(T.GetLocation()), Axis) / 100.0 - Half);
		}
	}
	AddInfo(FString::Printf(TEXT("%d trees, the closest %.1f m from the edge"), Trees, Closest));
	TestTrue(TEXT("trees stand behind the nets"), Trees > 1000 && Closest > 8.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSjezdDspTest, "Sjezd.Sound.FollowsTheRide", SjezdWowTestDetail::Flags)
bool FSjezdDspTest::RunTest(const FString&)
{
	using SjezdWowTestDetail::Listen;
	FSjezdSoundState S;
	TestTrue(TEXT("silence before the start"), Listen(S).Peak < 1e-4);
	S.bOn = true;
	S.V = 15.0;
	const auto Slow = Listen(S);
	S.V = 35.0;
	const auto Fast = Listen(S);
	S.Post = 1.0;
	const auto Tuck = Listen(S);
	S.Post = 0.0;
	S.bAir = true;
	const auto Air = Listen(S);
	S.bAir = false;
	S.ALat = 15.0;
	S.Skid = 0.5;
	const auto Skid = Listen(S);
	for (const auto& [Name, H] : {TPair<const TCHAR*, SjezdWowTestDetail::FHeard>(TEXT("15 m/s"), Slow), {TEXT("35 m/s"), Fast}, {TEXT("tuck"), Tuck}, {TEXT("air"), Air}, {TEXT("skid"), Skid}})
	{
		AddInfo(FString::Printf(TEXT("%s: rms %.3f, peak %.2f, %.0f crossings/s"), Name, H.Rms, H.Peak, H.Crossings));
		TestTrue(FString(Name) + TEXT(" audible and not clipped"), H.Rms > 0.005 && H.Peak < 1.0);
	}
	TestTrue(TEXT("faster is louder"), Fast.Rms > 1.5 * Slow.Rms);
	TestTrue(TEXT("the tuck is quieter"), Tuck.Rms < Fast.Rms);
	TestTrue(TEXT("a skid hisses"), Skid.Crossings > 1.5 * Fast.Crossings);
	return true;
}

#endif
