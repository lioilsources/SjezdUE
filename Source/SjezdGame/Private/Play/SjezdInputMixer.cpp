#include "Play/SjezdInputMixer.h"

#include "SjezdSim/Math.h"

namespace SjezdInputConst
{
	constexpr double RampPerS = 4.0, ReturnPerS = 6.0;
	constexpr double DeadZone = 0.12, Moved = 0.05;
}

FSjezdDevices SjezdKeysTowards(const sjezd::Input& Want, double Cx)
{
	constexpr double Tolerance = 0.08;
	FSjezdDevices D;
	D.bRight = Want.cx - Cx > Tolerance;
	D.bLeft = Want.cx - Cx < -Tolerance;
	D.bUp = Want.cy > 0.5;
	D.bDown = Want.cy < -0.5;
	D.bAction = Want.prejump;
	return D;
}

void FSjezdInputMixer::Read(const FSjezdDevices& In)
{
	const bool bKeys = In.bLeft || In.bRight || In.bUp || In.bDown || In.bAction;
	const bool bStick = FVector2D::Distance(In.Stick, SeenStick) > SjezdInputConst::Moved && In.Stick.Size() > SjezdInputConst::DeadZone;
	if (bStick || In.bPadAction) bPad = true;
	else if (bKeys) bPad = false;
	if (bStick) SeenStick = In.Stick;
	Now = In;
	Latched.bLeft |= In.bLeft;
	Latched.bRight |= In.bRight;
	Latched.bUp |= In.bUp;
	Latched.bDown |= In.bDown;
	Latched.bAction |= In.bAction;
	Latched.bPadAction |= In.bPadAction;
}

FSjezdInput FSjezdInputMixer::Sample(double Dt)
{
	using namespace SjezdInputConst;
	const double Target = (Latched.bRight ? 1.0 : 0.0) - (Latched.bLeft ? 1.0 : 0.0);
	const bool bReturning = Target == 0.0 || Target * KeyCx < 0.0;
	const double Max = (bReturning ? ReturnPerS : RampPerS) * Dt;
	KeyCx += FMath::Clamp(Target - KeyCx, -Max, Max);

	auto Axis = [](double X) { return FMath::Abs(X) < DeadZone ? 0.0 : FMath::Sign(X) * (FMath::Abs(X) - DeadZone) / (1.0 - DeadZone); };
	Last.Cx = sjezd::q8(bPad ? Axis(Now.Stick.X) : KeyCx);
	Last.Cy = sjezd::q8(bPad ? Axis(Now.Stick.Y) : (Latched.bUp ? 1.0 : 0.0) - (Latched.bDown ? 1.0 : 0.0));
	if (Now.Body)
	{
		Last.Cx = sjezd::q8(Now.Body->X);
		Last.Cy = sjezd::q8(Now.Body->Y);
	}
	Last.bAction = Latched.bAction || Latched.bPadAction;
	Latched = Now;
	return Last;
}

void FSjezdInputMixer::Reset()
{
	Now = Latched = {};
	KeyCx = 0.0;
	Last = {};
}
