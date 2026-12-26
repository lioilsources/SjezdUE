// Track geometry from the core: pure functions, track in, meshes out (plan ch. 10.1).
#pragma once

#include "CoreMinimal.h"
#include "Gen/SjezdMesh.h"
#include "SjezdSim/Piste.h"
#include "SjezdSim/Trough.h"

namespace SjezdGen
{
	constexpr double PieceLength = 48.0;

	/** Net behind the edge of the groomed piste, end of the modelled slope behind that edge [m]. */
	constexpr double NetGap = 4.0, SideWidth = 40.0;

	/** Height [m] of the snow, the slopes behind the nets included. */
	double SnowHeight(const sjezd::Piste& Piste, double S, double U);
	/** Groomed piste with its slopes and the ground around; the baked scene adds its own scenery. */
	SJEZDGAME_API TArray<FSjezdMesh> BuildPisteSnow(const sjezd::Piste& Piste);
	/** Grey version: snow, gates, nets, finish and the surrounding ground. */
	TArray<FSjezdMesh> BuildPiste(const sjezd::Piste& Piste);
	/** Ice, concrete shell, supports and the ground. */
	SJEZDGAME_API TArray<FSjezdMesh> BuildTroughBody(const sjezd::Trough& Trough);
	/** Grey version: the body, roof ribs and the finish. */
	TArray<FSjezdMesh> BuildTrough(const sjezd::Trough& Trough);
	/** Distance [m] along the track where the outer wall top lies, for tests. */
	/** The roof over a turn at one station: from the lip over the track, bottom to top, [lat, h] in metres. Empty where there is none. */
	TArray<FVector2D> RoofAt(const sjezd::TrackFrame& Frame, double S);
	/** Height above the floor of both wall tops, left and right, with their lateral positions. */
	TPair<FVector2D, FVector2D> WallTops(const sjezd::TrackFrame& Frame, double S);
	double TroughLip(const sjezd::TrackFrame& Frame, double S);
}
