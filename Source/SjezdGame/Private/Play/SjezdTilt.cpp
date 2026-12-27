#include "Play/SjezdTilt.h"

namespace SjezdTiltConst
{
	constexpr double RollFull = 22.0, PitchFull = 14.0, RollDead = 1.5, PitchDead = 3.0, Tau = 0.05;

	/** Linear behind the dead zone, clipped to 1. */
	double Curve(double Rad, double Dead, double Full)
	{
		const double Deg = FMath::RadiansToDegrees(FMath::UnwindRadians(Rad)), A = FMath::Abs(Deg);
		return A <= Dead ? 0.0 : FMath::Sign(Deg) * FMath::Min(1.0, (A - Dead) / (Full - Dead));
	}
}

void FSjezdTilt::Read(const FVector& Raw, double Dt, bool bPortrait)
{
	if (Raw.SizeSquared() < 0.1) return; // no sample in this frame, or no sensor at all
	if (bPortrait != bWasPortrait) bLive = false; // turned over: the old neutral position means nothing
	bWasPortrait = bPortrait;
	const FVector G = (Raw * (bPortrait ? SignsPortrait : Signs)).GetSafeNormal();
	Screen = FVector(G.Y, G.Z, -G.X);
	const double NewRoll = FMath::Asin(FMath::Clamp(Screen.X, -1.0, 1.0)), NewPitch = FMath::Atan2(-Screen.Z, -Screen.Y);
	const double K = bLive ? FMath::Min(1.0, Dt / SjezdTiltConst::Tau) : 1.0;
	Roll += (NewRoll - Roll) * K;
	Pitch += FMath::UnwindRadians(NewPitch - Pitch) * K;
	if (!bLive)
	{
		bLive = true;
		Calibrate();
	}
}

void FSjezdTilt::Calibrate()
{
	Roll0 = Roll;
	Pitch0 = Pitch;
}

FVector2D FSjezdTilt::Com() const
{
	using namespace SjezdTiltConst;
	return bLive ? FVector2D(Curve(Roll - Roll0, RollDead, RollFull), Curve(Pitch - Pitch0, PitchDead, PitchFull)) : FVector2D::ZeroVector;
}
