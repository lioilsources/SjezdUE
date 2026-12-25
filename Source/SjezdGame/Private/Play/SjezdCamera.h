// First-person camera of the four disciplines, same numbers as the web version (src/camera/rig.ts). No shake yet.
#pragma once

#include "CoreMinimal.h"
#include "Play/SjezdRun.h"

struct FSjezdView
{
	FVector Eye = FVector::ZeroVector;
	FRotator Rot = FRotator::ZeroRotator;
	/** Horizontal, the web uses FOVMODE_HORIZONTAL_FIXED too. */
	double Fov = 80.0;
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
