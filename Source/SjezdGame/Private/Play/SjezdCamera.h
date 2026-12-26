// First-person camera of the four disciplines, same numbers as the web version (src/camera/rig.ts, src/data/feel.ts).
#pragma once

#include "CoreMinimal.h"
#include "Play/SjezdRun.h"

struct FSjezdView
{
	FVector Eye = FVector::ZeroVector;
	FRotator Rot = FRotator::ZeroRotator;
	/** Horizontal, the web uses FOVMODE_HORIZONTAL_FIXED too. */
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
	FSjezdView ViewOf(ESjezdDiscipline Discipline, const FSjezdPose& P, bool bCalm);
}

/** What the rider feels on top of the plain view: shake and compression. Keeps its own time. */
struct FSjezdFeel
{
	void Reset() { *this = {}; }
	void Apply(ESjezdDiscipline Discipline, const FSjezdPose& P, const FSjezdLive& Live, double Dt, bool bCalm, FSjezdView& View);

private:
	double Phase = 0.0, Drop = 0.0;
};
