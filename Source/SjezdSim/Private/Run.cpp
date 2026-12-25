#pragma STDC FP_CONTRACT OFF
#include "SjezdSim/Run.h"
#include "SjezdSim/Const.h"
#include <cstring>

namespace sjezd {

static const char* const NAMES[GOLDEN_RUNS] = {
	"sjezd", "sjezd_bez_predskoku", "sjezd_bez_vajicka", "sjezd_asistovany", "sjezd_bez_rizeni", "sjezd_bez_rizeni_asist",
	"bob", "bob_bez_aero", "bob_bez_rizeni", "bob_bez_rizeni_asist",
	"skeleton", "skeleton_bez_aero", "skeleton_bez_rizeni", "skeleton_bez_rizeni_asist",
	"sane", "sane_bez_aero", "sane_bez_rizeni", "sane_bez_rizeni_asist",
};

const char* golden_name(int i) { return NAMES[i]; }

static SkiState run_ski(int i, const Piste& piste) {
	const bool assisted = i == 3 || i == 5;
	const SkiSim sim{piste, SKI, {assisted, assisted, assisted, false}};
	SkiBot bot(piste, SKI);
	SkiState st = ski_start(SKI);
	while (!st.done) {
		const Input ref = bot.ctrl(st);
		Input inp;
		switch (i) {
		case 4: inp.cy = 1.0; break;
		case 5: inp = with_guide(inp, ref); break;
		default:
			inp = ref;
			if (i == 1 || i == 3) inp.prejump = false;
			if (i == 2) inp.cy = 0.0;
		}
		step(sim, st, inp);
	}
	return st;
}

static SledState run_sled(int i, const Trough& trough) {
	const int variant = i % 4;
	const SledSim sim{trough, static_cast<SledKind>(i / 4), variant == 3};
	SledState st = sled_start(sim);
	while (!st.done) step(sim, st, variant < 2 ? sled_bot(sim, st, variant == 0) : Input{});
	return st;
}

RunResult run_golden(int i, const Piste& piste, const Trough& trough) {
	RunResult r{NAMES[i], i < 6, {}, {}};
	if (r.ski) r.skiState = run_ski(i, piste);
	else r.sledState = run_sled(i - 6, trough);
	return r;
}

uint64_t fingerprint(const RunResult& r) {
	uint64_t h = 1469598103934665603ull;
	auto add = [&h](double x) {
		uint64_t b;
		std::memcpy(&b, &x, sizeof b);
		for (int i = 0; i < 8; ++i) h = (h ^ ((b >> (8 * i)) & 0xff)) * 1099511628211ull;
	};
	if (r.ski) {
		const SkiState& s = r.skiState;
		for (double x : {s.s, s.u, s.v, s.psi, s.cx, s.post, s.t, s.vmax, s.gmax, s.time_exact, double(s.steps)}) add(x);
	} else {
		const SledState& s = r.sledState;
		for (double x : {s.s, s.u, s.vs, s.vu, s.cx, s.t, s.vmax, s.gmax, s.beta_max, s.time_exact, double(s.steps)}) add(x);
	}
	return h;
}

} // namespace sjezd
