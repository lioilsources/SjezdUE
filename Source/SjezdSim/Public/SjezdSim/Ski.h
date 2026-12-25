// Skier physics (spec ch. 6). Port of refsim simulate_ski.
#pragma once
#include "SjezdSim/Api.h"
#include "SjezdSim/Piste.h"
#include "SjezdSim/Types.h"
#include <array>

namespace sjezd {

/** Independent assists (spec ch. 9.3). refsim assisted=True means the first three. */
struct SkiAssists {
	bool clampSkid = false;
	bool autoPrejump = false;
	bool softLanding = false;
	bool netBounce = false; // not in refsim, off in golden runs
};

struct SkiState {
	double s = 0.0, u = 0.0, v = 0.0, psi = 0.0; // psi here is relative to the axis, positive to the RIGHT
	double cx = 0.0, post = 0.0, t = 0.0;
	int steps = 0;
	bool air = false;
	double vh = 0.0, vy = 0.0, y_air = 0.0;
	double pre_q = 0.0, pre_t = -9.0, land_t = -9.0;
	double jump_s0 = 0.0, jump_t0 = 0.0;
	bool absorbing = false;
	double absorb_th = 0.0;
	// derived each step for the HUD, camera and sound
	double a_n = 0.0, a_lat = 0.0, skid = 0.0, g_load = 1.0;
	bool off = false;
	// bookkeeping
	int gi = 0, missed = 0, net_hits = 0;
	int n_splits = 0, n_jumps = 0;
	std::array<double, MAX_SPLITS> splits{};
	std::array<Jump, MAX_JUMPS> jumps{};
	double vmax = 0.0, gmax = 0.0;
	Crash crash;
	bool finished = false, done = false;
	double time_exact = 0.0; // finish interpolated inside the last step
};

struct SkiSim {
	const Piste& piste;
	const SkiParams& p_;
	SkiAssists assists;
};

/** State after the bot start: pushes = 3.2 (spec ch. 9.2). */
SJEZD_API SkiState ski_start(const SkiParams& p_, double pushes = 3.2);
SJEZD_API double ski_hold(const SkiParams& p_, double post, double a_n, double grip);
/** Advance by DT. The only place where SkiState changes. */
SJEZD_API void step(const SkiSim& sim, SkiState& st, const Input& inp);

} // namespace sjezd
