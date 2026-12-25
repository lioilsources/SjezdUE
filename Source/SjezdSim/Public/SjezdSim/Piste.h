// Track 1, the downhill piste: axis, gates, reference line, surface.
#pragma once
#include "SjezdSim/Api.h"
#include "SjezdSim/TrackFrame.h"

namespace sjezd {

struct Gate {
	double s, uc, hw;
};

struct SJEZD_API Piste {
	Piste();
	TrackFrame frame;
	std::vector<Gate> gates;
	std::vector<double> lips;
	double s_fin;

	/** Reference line of the bot: smooth path through the gate centres. */
	double line(double s) const;
	/** Height of the snow surface. */
	double surface_y(double s, double u) const;

private:
	struct Pt {
		double s, u;
	};
	std::vector<Pt> pts_;
};

} // namespace sjezd
