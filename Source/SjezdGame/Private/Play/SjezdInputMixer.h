// Merges keyboard and gamepad into one centre-of-mass input (plan ch. 9.4). The source that moved last is active.
#pragma once

#include "CoreMinimal.h"
#include "Play/SjezdRun.h"

/** Raw device state of one frame. */
struct FSjezdDevices
{
	bool bLeft = false, bRight = false, bUp = false, bDown = false, bAction = false;
	FVector2D Stick = FVector2D::ZeroVector; // +X right, +Y forward
	bool bPadAction = false;
	/** Phone: the centre of mass from the tilt or the touch stick, already shaped. */
	TOptional<FVector2D> Body;
};

/** Keys a player would hold to get the wanted input, given the current cx (tools and tests). */
FSjezdDevices SjezdKeysTowards(const sjezd::Input& Want, double Cx);

class FSjezdInputMixer
{
public:
	/** Call once per frame. A press shorter than a frame still counts for one step. */
	void Read(const FSjezdDevices& In);
	/** One core step; quantised to int8. */
	FSjezdInput Sample(double Dt);
	void Reset();

	FSjezdInput Last;

private:
	FSjezdDevices Now;
	FSjezdDevices Latched;
	FVector2D SeenStick = FVector2D::ZeroVector;
	bool bPad = false;
	double KeyCx = 0.0;
};
