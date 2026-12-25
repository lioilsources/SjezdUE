// Track axis built from a recipe (spec ch. 4.3). Immutable after construction.
#pragma once
#include "SjezdSim/Api.h"
#include "SjezdSim/Recipe.h"
#include <cstddef>
#include <vector>

namespace sjezd {

struct FrameSample {
	double x, y, z, psi; // z = left of the start heading, psi positive to the left
};

enum class Prop { W, cf, grip, rho };

class SJEZD_API TrackFrame {
public:
	struct Seg {
		Segment d;
		double L, kmax, s0, s1;
	};

	TrackFrame(const Segment* recipe, size_t n);

	double length() const { return length_; }
	double kappa(double s) const;
	double bank(double s) const;
	double theta(double s) const;
	double dtheta(double s) const;
	double prop(Prop key, double s, double blend = 20.0) const;
	double yc(double s) const;
	FrameSample sample(double s) const;
	const Seg* find(const char* name) const;
	/** Start of the named segment, -1 when it does not exist. */
	double s_of(const char* name) const;
	const std::vector<Seg>& segs() const { return segs_; }

private:
	size_t seg_at(double s) const;

	std::vector<Seg> segs_;
	std::vector<FrameSample> pts_;
	double length_ = 0.0;
};

} // namespace sjezd
