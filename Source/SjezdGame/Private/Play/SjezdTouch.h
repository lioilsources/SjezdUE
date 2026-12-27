// Fingers on the screen: buttons, floating stick under the left thumb, action anywhere else (spec ch. 10.2).
// Positions are fractions of the screen, so nothing here depends on the device.
#pragma once

#include "Play/SjezdSession.h"

enum class ESjezdButton : uint8 { None, Sjezd, Bob, Skeleton, Sane, Mode, Control, Start, Again, Menu, Gyro };

struct FSjezdButton
{
	ESjezdButton Id = ESjezdButton::None;
	FBox2D Box;
};

struct FSjezdFinger
{
	bool bDown = false;
	FVector2D At = FVector2D::ZeroVector;
};

class FSjezdTouch
{
public:
	static constexpr int32 Fingers = 5;
	/** Width of the screen over its height. */
	double Aspect = 2.0;
	bool Portrait() const { return Aspect < 1.0; }

	/** What can be pressed now; the HUD draws the same list. */
	static TArray<FSjezdButton> Buttons(ESjezdPhase Phase, double PhaseT, bool bGyroTest, bool bPortrait);
	/** Full deflection of the stick as a share of the shorter side, 70 px on the web. */
	static constexpr double Full = 0.18;

	/** Returns the button a finger has just landed on. */
	ESjezdButton Read(TConstArrayView<FSjezdFinger> Now, TConstArrayView<FSjezdButton> Shown, bool bStick);
	void Release() { *this = FSjezdTouch{Aspect}; }

	/** Stick deflection, +Y forward. */
	FVector2D Com = FVector2D::ZeroVector;
	bool bAction = false;
	/** Where the stick was put down, for drawing. */
	TOptional<FVector2D> Origin;

	FSjezdTouch() = default;
	explicit FSjezdTouch(double InAspect) : Aspect(InAspect) {}

private:
	enum class ERole : uint8 { Up, Button, Stick, Action };
	ERole Roles[Fingers] = {};
};
