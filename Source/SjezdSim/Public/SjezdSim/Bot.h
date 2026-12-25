// Reference riders (spec ch. 16.2): ghost Trener, guiding hand, golden runs.
#pragma once
#include "SjezdSim/Api.h"
#include "SjezdSim/Ski.h"
#include "SjezdSim/Sled.h"

namespace sjezd {

class SJEZD_API SkiBot {
public:
	SkiBot(const Piste& piste, const SkiParams& p_) : piste_(piste), p_(p_) {}
	/** Fires each prejump once per run, so a bot serves a single run. */
	Input ctrl(const SkiState& st);

private:
	const Piste& piste_;
	const SkiParams& p_;
	uint32_t fired_ = 0;
};

SJEZD_API Input sled_bot(const SledSim& sim, const SledState& st, bool aero = true);

} // namespace sjezd
