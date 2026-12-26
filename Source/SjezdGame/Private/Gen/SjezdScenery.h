// Scenery of the baked piste: trees, gates, nets, banners, start, finish, far ridges, body of the rider (plan ch. 11.5).
#pragma once

#include "Gen/SjezdMesh.h"
#include "SjezdSim/Piste.h"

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
	/** Glowing colour share, so that gates stay readable in the shade. */
	bool bBright = false;
};

namespace SjezdGen
{
	SJEZDGAME_API TArray<FSjezdProp> BuildPisteScenery(const sjezd::Piste& Piste);
	/** First-person parts in camera space, X forward: Ski, Hand, Cowl, Rim, Boot. */
	SJEZDGAME_API TArray<FSjezdProp> BuildBody();
	/** Changes whenever any generated vertex or place moves by about a millimetre. */
	SJEZDGAME_API uint32 Fingerprint();
}
