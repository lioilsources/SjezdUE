// The 18 golden scenarios (spec ch. 16.1) and the guiding hand. Shared by simcli and the engine test.
#pragma once
#include "SjezdSim/Api.h"
#include "SjezdSim/Bot.h"
#include "SjezdSim/Math.h"

namespace sjezd {

/** Guiding hand of the assisted downhill: 60 % of the reference steering is added to the player. */
inline Input with_guide(Input inp, const Input& guide) {
	inp.cx = clamp(inp.cx + 0.6 * guide.cx, -1.0, 1.0);
	return inp;
}

struct RunResult {
	const char* name;
	bool ski;
	SkiState skiState;   // valid when ski
	SledState sledState; // valid when !ski
};

constexpr int GOLDEN_RUNS = 18;
SJEZD_API const char* golden_name(int i);
/** Simulate one golden scenario from the start to the finish or crash. */
SJEZD_API RunResult run_golden(int i, const Piste& piste, const Trough& trough);
/** FNV-1a over the exact bits of the final state, to compare builds. */
SJEZD_API uint64_t fingerprint(const RunResult& r);

} // namespace sjezd
