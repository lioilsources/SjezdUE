#include "Play/SjezdCamera.h"

#include "SjezdSim/Const.h"
#include "SjezdUnits.h"

using SjezdUnits::BasisAt;
using SjezdUnits::CM;
using SjezdUnits::FBasis;

namespace SjezdCameraConst
{
	struct FProfile
	{
		double Eye, EyeAero, Roll, Fov0, Fov1, ShiftCx;
		double AeroPitchDeg; // view pitch in the tuck / aero posture, + = up
	};
	constexpr FProfile Profiles[SJEZD_DISCIPLINES] = {
		{1.55, 1.05, 0.6, 78, 14, 0.1, -6},
		{0.62, 0.56, 0.85, 80, 12, 0.04, 0},
		{0.16, 0.11, 0.9, 85, 15, 0.04, -6},
		{0.28, 0.28, 0.9, 82, 14, 0.04, 14},
	};
	constexpr double LookAhead = 12.0, VRef = 45.0, PortraitPitchDeg = -12.0;
}

FSjezdContact SjezdCamera::ContactOf(ESjezdDiscipline Discipline, const FSjezdPose& P)
{
	const sjezd::TrackFrame& Frame = FSjezdTracks::Get().Frame(Discipline);
	const FBasis B = BasisAt(Frame, P.S);
	if (Discipline == ESjezdDiscipline::Sjezd) return {SjezdUnits::AtHeight(Frame, P.S, P.Lat, P.Y), FVector::UpVector, B.F};
	return {B.At(P.Lat, P.Y), B.N * FMath::Cos(P.Beta) - B.R * FMath::Sin(P.Beta), B.F};
}

FSjezdView SjezdCamera::ViewOf(ESjezdDiscipline Discipline, const FSjezdPose& P, bool bCalm, double Aspect)
{
	using namespace SjezdCameraConst;
	const FProfile& Prof = Profiles[static_cast<int32>(Discipline)];
	const bool bSki = Discipline == ESjezdDiscipline::Sjezd;
	const sjezd::TrackFrame& Frame = FSjezdTracks::Get().Frame(Discipline);
	const FBasis B = BasisAt(Frame, P.S);
	const FVector Ahead = BasisAt(Frame, FMath::Min(P.S + LookAhead, Frame.length() - 1.0)).F;
	const FSjezdContact Contact = ContactOf(Discipline, P);
	const FVector Side = bSki ? B.R : B.R * FMath::Cos(P.Beta) + B.N * FMath::Sin(P.Beta);

	FVector VDir = B.F * FMath::Cos(P.Psi) + Side * FMath::Sin(P.Psi);
	if (P.bAir) VDir = (FVector(VDir.X, VDir.Y, 0.0).GetSafeNormal() * P.Vh + FVector::UpVector * P.Vy).GetSafeNormal();
	const FVector Dir = (Ahead * 0.7 + VDir * 0.3).GetSafeNormal();
	const double Pitch = FMath::DegreesToRadians(Prof.AeroPitchDeg * P.Post + (Aspect < 1.0 ? PortraitPitchDeg : 0.0));
	const double Calm = bCalm ? 0.5 : 1.0;

	FVector Look, Up;
	if (bSki)
	{
		const double Roll = Prof.Roll * P.Lean * Calm;
		Look = (Dir + FVector::UpVector * FMath::Sin(Pitch)).GetSafeNormal();
		const FVector Right = FVector::CrossProduct(FVector::UpVector, Look).GetSafeNormal();
		Up = FVector::UpVector * FMath::Cos(Roll) + Right * FMath::Sin(Roll);
	}
	else
	{
		const double Roll = Prof.Roll * P.Beta * Calm;
		Up = B.N * FMath::Cos(Roll) - B.R * FMath::Sin(Roll);
		Look = (Dir + Up * FMath::Tan(Pitch)).GetSafeNormal();
	}
	FSjezdView V;
	V.Eye = Contact.Pos + (Contact.Up * FMath::Lerp(Prof.Eye, Prof.EyeAero, P.Post) + Side * (Prof.ShiftCx * P.Cx)) * CM;
	V.Rot = FRotationMatrix::MakeFromXZ(Look, Up).Rotator();
	V.Fov = Prof.Fov0 + Prof.Fov1 * FMath::Square(P.V / VRef);
	if (Aspect < 1.0) V.Fov = FMath::RadiansToDegrees(2.0 * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(V.Fov) / 2.0) * Aspect));
	return V;
}

void FSjezdFeel::Apply(ESjezdDiscipline Discipline, const FSjezdPose& P, const FSjezdLive& Live, double Dt, bool bCalm, FSjezdView& View)
{
	// amplitude = PerV * v * roughness [m], 18 to 35 Hz with speed
	constexpr double PerV = 0.00022, IceRough = 0.6, HzMin = 18.0, HzMax = 35.0, RadPerM = 1.4;
	constexpr double Rough[SJEZD_DISCIPLINES] = {1.0, 0.45, 0.8, 0.65};
	// compression above 1.5 G lowers the skier's eye by up to 8 cm
	constexpr double FromG = 1.5, FullG = 3.0, MaxDrop = 0.08, DropTau = 0.08;

	const FRotationMatrix Axes(View.Rot);
	const FVector Right = Axes.GetUnitAxis(EAxis::Y), Up = Axes.GetUnitAxis(EAxis::Z);
	if (Discipline == ESjezdDiscipline::Sjezd)
	{
		const double Target = P.bAir ? 0.0 : MaxDrop * FMath::Clamp((Live.G - FromG) / (FullG - FromG), 0.0, 1.0);
		Drop += (Target - Drop) * FMath::Min(1.0, Dt / DropTau);
		View.Eye.Z -= Drop * SjezdUnits::CM;
	}
	// a wall touch throws the eye off the wall: damped wobble and a short flash at the edges
	constexpr double JoltPerV = 0.025, JoltMax = 0.07, JoltDecay = 0.22, JoltHz = 9.0, FlashT = 0.25, FlashPerV = 0.35;
	if (Live.HitAge < FlashT) View.Flash = FMath::Min(1.0, FlashPerV * FMath::Abs(Live.HitV)) * (1.0 - Live.HitAge / FlashT);
	if (bCalm || P.bAir) return;
	if (Live.HitAge < 1.5)
	{
		const double Jolt = FMath::Min(JoltMax, JoltPerV * FMath::Abs(Live.HitV)) * FMath::Exp(-Live.HitAge / JoltDecay) * FMath::Cos(UE_DOUBLE_TWO_PI * JoltHz * Live.HitAge);
		View.Eye -= Right * (FMath::Sign(Live.HitV) * Jolt * SjezdUnits::CM);
	}
	const double Amp = PerV * P.V * Rough[static_cast<int32>(Discipline)] * (Live.Grip < 1.0 ? IceRough : 1.0);
	Phase = FMath::Fmod(Phase + FMath::Lerp(HzMin, HzMax, FMath::Clamp(P.V / 40.0, 0.0, 1.0)) * Dt, 1000.0);
	const double K = UE_DOUBLE_TWO_PI * Phase;
	const double X = Amp * (0.6 * FMath::Sin(K) + 0.4 * FMath::Sin(1.37 * K + 1.3));
	const double Y = Amp * (0.55 * FMath::Sin(1.13 * K + 0.4) + 0.45 * FMath::Sin(1.71 * K + 2.1));
	View.Eye += (Right * X + Up * Y) * SjezdUnits::CM;
	View.Rot = (FQuat(Axes.GetUnitAxis(EAxis::X), RadPerM * Amp * FMath::Sin(0.83 * K + 0.7)) * View.Rot.Quaternion()).Rotator();
}
