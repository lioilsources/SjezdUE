// First-person camera of the four disciplines, same numbers as the web version (src/camera/rig.ts, src/data/feel.ts).
#pragma once

#include "CoreMinimal.h"
#include "Play/SjezdRun.h"

struct FSjezdView
{
	FVector Eye = FVector::ZeroVector;
	FRotator Rot = FRotator::ZeroRotator;
	/** Horizontal, whatever the shape of the screen. */
	double Fov = 80.0;
	/** Darkened edges after a wall touch, 0..1. */
	double Flash = 0.0;
};

/** Contact point and surface normal under the rider. */
struct FSjezdContact
{
	FVector Pos, Up, Forward;
};

namespace SjezdCamera
{
	FSjezdContact ContactOf(ESjezdDiscipline Discipline, const FSjezdPose& P);
	/** Aspect = width over height; a tall screen takes the angle of the profile vertically and looks a little down, as on the web. */
	FSjezdView ViewOf(ESjezdDiscipline Discipline, const FSjezdPose& P, bool bCalm, double Aspect);
}

/** What the rider feels on top of the plain view: shake and compression. Keeps its own time. */
struct FSjezdFeel
{
	void Reset() { *this = {}; }
	void Apply(ESjezdDiscipline Discipline, const FSjezdPose& P, const FSjezdLive& Live, double Dt, bool bCalm, FSjezdView& View);

private:
	double Phase = 0.0, Drop = 0.0;
};
