#include "Play/SjezdCamera.h"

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
	constexpr double LookAhead = 12.0, VRef = 45.0;
}

FSjezdContact SjezdCamera::ContactOf(ESjezdDiscipline Discipline, const FSjezdPose& P)
{
	const sjezd::TrackFrame& Frame = FSjezdTracks::Get().Frame(Discipline);
	const FBasis B = BasisAt(Frame, P.S);
	if (Discipline == ESjezdDiscipline::Sjezd) return {SjezdUnits::AtHeight(Frame, P.S, P.Lat, P.Y), FVector::UpVector, B.F};
	return {B.At(P.Lat, P.Y), B.N * FMath::Cos(P.Beta) - B.R * FMath::Sin(P.Beta), B.F};
}

FSjezdView SjezdCamera::ViewOf(ESjezdDiscipline Discipline, const FSjezdPose& P, bool bCalm)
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
	const double Pitch = FMath::DegreesToRadians(Prof.AeroPitchDeg) * P.Post;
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
	return V;
}
