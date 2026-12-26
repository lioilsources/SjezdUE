// Scenery of the baked tracks: trees, gates, nets, banners, start, finish, far ridges, body of the rider (plan ch. 11.5).
#pragma once

#include "Gen/SjezdMesh.h"
#include "SjezdSim/Piste.h"
#include "SjezdSim/Trough.h"

/** One mesh and every place where it stands. */
struct FSjezdProp
{
	/** Asset name without the SM_ prefix. */
	FString Name;
	FSjezdMesh Mesh;
	TArray<FTransform> At;
	/** Instances farther than this are not drawn [m]; 0 = always drawn. */
	double Cull = 0.0;
	bool bShadow = true;
	/** Share of the colour that glows, so that gates stay readable in the shade; lamps are above 1. */
	double Glow = 0.0;
};

namespace SjezdGen
{
	SJEZDGAME_API TArray<FSjezdProp> BuildPisteScenery(const sjezd::Piste& Piste);
	SJEZDGAME_API TArray<FSjezdProp> BuildTroughScenery(const sjezd::Trough& Trough);
	/** Everything that stands on one track, ground included; no places = one mesh at the origin. */
	SJEZDGAME_API TArray<FSjezdProp> BuildScene(bool bTrough);
	/** First-person parts in camera space, X forward: Ski, Hand, Cowl, Rim, Boot. */
	SJEZDGAME_API TArray<FSjezdProp> BuildBody();
	/** Changes whenever any generated vertex or place moves by about a millimetre. */
	SJEZDGAME_API uint32 Fingerprint();
}
