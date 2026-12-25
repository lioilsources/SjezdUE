// Track geometry from the core: pure functions, track in, meshes out (plan ch. 10.1).
#pragma once

#include "CoreMinimal.h"
#include "Gen/SjezdMesh.h"
#include "SjezdSim/Piste.h"
#include "SjezdSim/Trough.h"

namespace SjezdGen
{
	constexpr double PieceLength = 48.0;

	/** Snow, gates, nets, finish and the surrounding ground. */
	TArray<FSjezdMesh> BuildPiste(const sjezd::Piste& Piste);
	/** Ice, concrete shell, supports, roof ribs, finish and the ground. */
	TArray<FSjezdMesh> BuildTrough(const sjezd::Trough& Trough);
	/** Distance [m] along the track where the outer wall top lies, for tests. */
	double TroughLip(const sjezd::TrackFrame& Frame, double S);
}
