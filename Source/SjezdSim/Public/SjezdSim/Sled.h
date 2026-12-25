// Sled physics in the trough (spec ch. 8): bob, skeleton, luge. Port of refsim simulate_sled.
#pragma once
#include "SjezdSim/Api.h"
#include "SjezdSim/Trough.h"
#include "SjezdSim/Types.h"
#include <array>

namespace sjezd {

enum class SledKind { bob, skeleton, sane };

SJEZD_API const SledParams& sled_params(SledKind kind);
/** Direction of cy that gives the aero posture (spec ch. 8.3; not in refsim). */
SJEZD_API double aero_dir(SledKind kind);

struct SledState {
	double s = 0.0, u = 0.0, vs = 0.5, vu = 0.0, cx = 0.0, t = 0.0;
	int steps = 0;
	// derived each step for the HUD, camera and sound
	double a_n = 0.0, beta = 0.0;
	bool pushing = false, stab = false;
	double hit_t = -9.0, hit_v = 0.0; // last wall touch, hit_v signed, + to the right
	// bookkeeping
	bool clock_on = false;
	double t_clock = 0.0, t_clock_exact = 0.0, v_clock = 0.0;
	int n_splits = 0, hits = 0, lip_hits = 0;
	std::array<double, MAX_SPLITS> splits{};
	double vmax = 0.0, gmax = 0.0, beta_max = 0.0;
	Crash crash;
	bool finished = false, done = false;
	double time_exact = 0.0;
};

struct SledSim {
	const Trough& trough;
	SledKind kind;
	bool assisted = false; // extra lateral damping
	double start_q = 0.85; // bot start
};

/** State after the bot start (spec ch. 9.2). */
SJEZD_API SledState sled_start(const SledSim& sim);
/** Advance by DT. The only place where SledState changes. */
SJEZD_API void step(const SledSim& sim, SledState& st, const Input& inp);

} // namespace sjezd
