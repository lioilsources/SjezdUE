// The only place where core coordinates (x forward, zLeft, y up, metres) become Unreal ones
// (X forward, Y right, Z up, centimetres), plan ch. 9.1.
#pragma once

#include "CoreMinimal.h"
#include "SjezdSim/TrackFrame.h"

namespace SjezdUnits
{
	constexpr double CM = 100.0;

	/** Axis point [cm] and unit vectors at one station: forward, right, up in the cross-section. */
	struct FBasis
	{
		FVector C, F, R, N;
		/** Point given in the cross-section: lat to the right, h along the normal [m]. */
		FVector At(double Lat, double H) const { return C + (R * Lat + N * H) * CM; }
	};

	inline FVector Point(double X, double Y, double ZLeft) { return FVector(X, -ZLeft, Y) * CM; }

	FBasis BasisAt(const sjezd::TrackFrame& Frame, double S);
	/** Point u metres right of the axis at the absolute height Y [m]. */
	FVector AtHeight(const sjezd::TrackFrame& Frame, double S, double U, double Y);
}
