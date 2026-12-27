// The phone as the centre of mass: gravity vector -> screen axes -> roll and pitch (spec ch. 10.1, plan ch. 13.3).
#pragma once

#include "CoreMinimal.h"

class FSjezdTilt
{
public:
	/**
	 * Signs that turn the engine's vector into gravity with X into the screen, Y right, Z up. They differ
	 * between the platforms and on iOS also with the screen, see Config/DefaultSjezdGyro.ini.
	 */
	FVector Signs = FVector::OneVector, SignsPortrait = FVector::OneVector;

	/** Raw = gravity from GetInputMotionState, zero when the sensors are silent. */
	void Read(const FVector& Raw, double Dt, bool bPortrait);
	/** The way the phone is held now becomes the neutral position. */
	void Calibrate();
	bool Live() const { return bLive; }
	/** Centre of mass, +X right, +Y forward, dead zones and full range applied. */
	FVector2D Com() const;

	/** Gravity on the screen: x right, y up, z towards the player. */
	FVector Screen = FVector::ZeroVector;
	/** Filtered [rad]; roll + = right edge down, pitch + = top edge away. */
	double Roll = 0.0, Pitch = 0.0;

private:
	double Roll0 = 0.0, Pitch0 = 0.0;
	bool bLive = false, bWasPortrait = false;
};
