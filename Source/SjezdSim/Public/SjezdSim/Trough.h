// Track 2, the ice trough: axis, cross profile (spec ch. 7).
#pragma once
#include "SjezdSim/TrackFrame.h"

namespace sjezd {

struct TroughPoint {
	double beta, d, h; // surface angle, horizontal offset from the axis, height above the floor
	bool on_arc;
	double w_lip;
};

/** Cross profile on the OUTER side of the bend; w grows towards the outer wall. */
TroughPoint trough_profile(double w, double b, double rho, double u_w);

struct Trough {
	Trough();
	TrackFrame frame;
	double s_fin;
};

} // namespace sjezd
