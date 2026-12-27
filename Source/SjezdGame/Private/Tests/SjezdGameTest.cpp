// Orientation, mesh against physics, the session loop and full keyboard rides (plan ch. 9.1, U3).
#include "Gen/SjezdGen.h"
#include "Math/RandomStream.h"
#include "Misc/AutomationTest.h"
#include "Play/SjezdCamera.h"
#include "Play/SjezdInputMixer.h"
#include "Play/SjezdSession.h"
#include "SjezdSim/Const.h"
#include "SjezdUnits.h"
#include "View/SjezdTexts.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SjezdGameTestDetail
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Distance [cm] from a point to the closest triangle of one part near the station S. */
	double DistanceTo(const TArray<FSjezdMesh>& Meshes, ESjezdPart Part, double S, const FVector& P)
	{
		double Best = UE_BIG_NUMBER;
		for (const FSjezdMesh& M : Meshes)
		{
			if (M.Part != Part) continue;
			for (const FIntVector3& T : M.Triangles)
			{
				if (FMath::Abs(M.Vertices[T.X].UV.Y - S) > 2.5) continue;
				Best = FMath::Min(Best, FVector::Distance(P, FMath::ClosestPointOnTriangleToPoint(P, M.Vertices[T.X].Pos, M.Vertices[T.Y].Pos, M.Vertices[T.Z].Pos)));
			}
		}
		return Best;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSjezdOrientationTest, "Sjezd.Game.Orientation", SjezdGameTestDetail::Flags)
bool FSjezdOrientationTest::RunTest(const FString&)
{
	const sjezd::Piste& Piste = FSjezdTracks::Get().Piste;
	const sjezd::TrackFrame& Frame = Piste.frame;
	for (ESjezdDiscipline D : {ESjezdDiscipline::Sjezd, ESjezdDiscipline::Bob})
	{
		const sjezd::TrackFrame& F = FSjezdTracks::Get().Frame(D);
		for (double S = 0.0; S < F.length(); S += 5.0) TestTrue(TEXT("section normal points up"), SjezdUnits::BasisAt(F, S).N.Z > 0.0);
	}
	// Karusel is a left bend: seen from its entry the track ends up on the left, where Unreal's Y falls
	const auto* Karusel = Frame.find("Karusel");
	const SjezdUnits::FBasis In = SjezdUnits::BasisAt(Frame, Karusel->s0), Past = SjezdUnits::BasisAt(Frame, Karusel->s1);
	TestTrue(TEXT("Karusel turns left"), ((Past.C - In.C) | In.R) < 0.0);
	TestTrue(TEXT("heading turns towards -Y"), Past.F.Y < In.F.Y);
	// gate 4 stands right of the axis on the screen
	const sjezd::Gate& Gate = Piste.gates[3];
	FSjezdPose Pose;
	Pose.S = Gate.s - 20.0;
	Pose.Y = Piste.surface_y(Pose.S, 0.0);
	Pose.V = 20.0;
	const FSjezdView View = SjezdCamera::ViewOf(ESjezdDiscipline::Sjezd, Pose, false, 1.6);
	const FVector Axis = SjezdUnits::BasisAt(Frame, Gate.s).C;
	TestTrue(TEXT("gate 4 is on the right"), ((SjezdUnits::AtHeight(Frame, Gate.s, Gate.uc, Axis.Z / 100.0) - Axis) | FRotationMatrix(View.Rot).GetUnitAxis(EAxis::Y)) > 0.0);
	// a tall screen keeps the angle of the profile, but vertically, and looks lower
	const FSjezdView Tall = SjezdCamera::ViewOf(ESjezdDiscipline::Sjezd, Pose, false, 0.5);
	auto Half = [](double Deg) { return FMath::Tan(FMath::DegreesToRadians(Deg) / 2.0); };
	TestTrue(TEXT("vertical angle of the tall screen"), FMath::IsNearlyEqual(Half(Tall.Fov) / 0.5, Half(View.Fov), 1e-6));
	TestTrue(TEXT("the tall screen looks lower"), Tall.Rot.Pitch < View.Rot.Pitch - 8.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSjezdMeshTest, "Sjezd.Game.MeshMatchesPhysics", SjezdGameTestDetail::Flags)
bool FSjezdMeshTest::RunTest(const FString&)
{
	const FSjezdTracks& Tracks = FSjezdTracks::Get();
	const TArray<FSjezdMesh> Piste = SjezdGen::BuildPiste(Tracks.Piste), Trough = SjezdGen::BuildTrough(Tracks.Trough);
	FRandomStream Random(20261225);
	double WorstPiste = 0.0, WorstTrough = 0.0;
	for (int32 I = 0; I < 200; ++I)
	{
		{
			const sjezd::TrackFrame& F = Tracks.Piste.frame;
			const double S = Random.FRandRange(0.5, F.length() - 1.0), Edge = F.prop(sjezd::Prop::W, S) / 2.0 + 4.0, U = Random.FRandRange(-Edge, Edge);
			WorstPiste = FMath::Max(WorstPiste, SjezdGameTestDetail::DistanceTo(Piste, ESjezdPart::Snow, S, SjezdUnits::AtHeight(F, S, U, Tracks.Piste.surface_y(S, U))));
		}
		{
			// everywhere the middle of a sled can be, up to the lip
			const sjezd::TrackFrame& F = Tracks.Trough.frame;
			const double S = Random.FRandRange(0.5, F.length() - 1.0), Out = sjezd::sign(F.kappa(S)), Uw = sjezd::ICE.W / 2.0;
			const double W = Random.FRandRange(-Uw, SjezdGen::TroughLip(F, S));
			const sjezd::TroughPoint T = sjezd::trough_profile(W, F.bank(S), F.prop(sjezd::Prop::rho, S, 0.0), Uw);
			const double D = SjezdGameTestDetail::DistanceTo(Trough, ESjezdPart::Ice, S, SjezdUnits::BasisAt(F, S).At(Out * T.d, T.h));
			if (D > 2.0) AddInfo(FString::Printf(TEXT("ice %.2f cm off at s %.2f, w %.2f of %.2f"), D, S, W, SjezdGen::TroughLip(F, S)));
			WorstTrough = FMath::Max(WorstTrough, D);
		}
	}
	AddInfo(FString::Printf(TEXT("worst distance: piste %.2f cm, trough %.2f cm"), WorstPiste, WorstTrough));
	TestTrue(TEXT("piste mesh within 2 cm of the physics"), WorstPiste <= 2.0);
	TestTrue(TEXT("trough mesh within 2 cm of the physics"), WorstTrough <= 2.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSjezdSessionTest, "Sjezd.Game.Session", SjezdGameTestDetail::Flags)
bool FSjezdSessionTest::RunTest(const FString&)
{
	FSjezdSession Session;
	auto Idle = [] { return FSjezdInput(); };
	TestEqual(TEXT("a long frame is cut to 8 steps"), Session.Tick(1.0, Idle), 8);
	TestTrue(TEXT("nothing left to catch up"), Session.Tick(0.0, Idle) <= 1);
	Session.Go();
	int32 Beeps = 0;
	bool bGo = false;
	for (int32 I = 0; I < 120 && !bGo; ++I)
	{
		Session.Tick(1.0 / 60.0, Idle);
		for (ESjezdEvent E : Session.Events)
		{
			Beeps += E == ESjezdEvent::Beep;
			bGo |= E == ESjezdEvent::Go;
		}
		Session.Events.Reset();
	}
	TestEqual(TEXT("three beeps"), Beeps, FSjezdSession::CountdownBeeps);
	TestTrue(TEXT("run started"), bGo && Session.Phase == ESjezdPhase::Run);
	const double T0 = FPlatformTime::Seconds();
	Session.Reset(ESjezdDiscipline::Bob, true);
	const double Ms = (FPlatformTime::Seconds() - T0) * 1e3;
	AddInfo(FString::Printf(TEXT("restart %.3f ms"), Ms));
	TestTrue(TEXT("restart under 0.5 s"), Ms < 500.0 && Session.Phase == ESjezdPhase::Ready);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSjezdRidesTest, "Sjezd.Game.KeyboardRides", SjezdGameTestDetail::Flags)
bool FSjezdRidesTest::RunTest(const FString&)
{
	FSjezdSession Session;
	for (int32 I = 0; I < 2 * SJEZD_DISCIPLINES; ++I)
	{
		FSjezdInputMixer Mixer;
		Session.Reset(static_cast<ESjezdDiscipline>(I % SJEZD_DISCIPLINES), I >= SJEZD_DISCIPLINES);
		Session.Go();
		for (int32 Frame = 0; Frame < 60 * 180 && (Session.Phase == ESjezdPhase::Countdown || Session.Phase == ESjezdPhase::Run); ++Frame)
		{
			Mixer.Read(SjezdKeysTowards(Session.Advice(), Mixer.Last.Cx));
			Session.Tick(1.0 / 60.0, [&Mixer] { return Mixer.Sample(sjezd::DT); });
		}
		const FString Name = FString::Printf(TEXT("discipline %d %s"), I % SJEZD_DISCIPLINES, Session.bAssisted ? TEXT("assisted") : TEXT("manual"));
		AddInfo(FString::Printf(TEXT("%s: status %d, %.3f s, Coach %.3f s, s %.1f"), *Name, static_cast<int32>(Session.Result.Status),
			Session.Result.Time, Session.Ghost().Final.Time, Session.Result.S));
		TestTrue(Name + TEXT(" reaches the finish"), Session.Phase == ESjezdPhase::Outrun);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSjezdTextsTest, "Sjezd.Game.Texts", SjezdGameTestDetail::Flags)
bool FSjezdTextsTest::RunTest(const FString&)
{
	TArray<FString> Cs, En;
	SjezdTexts::Load(TEXT("cs")).GetKeys(Cs);
	SjezdTexts::Load(TEXT("en")).GetKeys(En);
	Cs.Sort();
	En.Sort();
	TestTrue(TEXT("both languages have the same keys"), !Cs.IsEmpty() && Cs == En);
	return true;
}

#endif
