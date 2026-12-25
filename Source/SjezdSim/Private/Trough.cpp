#pragma STDC FP_CONTRACT OFF
#include "SjezdSim/Trough.h"
#include "SjezdSim/Const.h"
#include <iterator>

namespace sjezd {

Trough::Trough() : frame(ICE_RECIPE, std::size(ICE_RECIPE)), s_fin(frame.s_of(ICE_FINISH)) {}

TroughPoint trough_profile(double w, double b, double rho, double u_w) {
	const double u_f = ICE.u_f;
	const double q = dmin(1.0, 2.0 * b); // full wall height already halfway through the ramp
	const double beta_m = q * ICE.beta_top;
	const double w_lip = u_f + (u_w - u_f) * (1.0 - q) + rho * ICE.beta_top * q;
	if (w <= u_f || beta_m <= 0.0) return {0.0, w, 0.0, false, w_lip};
	const double a = (w - u_f) / rho;
	if (a <= beta_m) return {a, u_f + rho * std::sin(a), rho * (1.0 - std::cos(a)), true, w_lip};
	const double e = w - u_f - rho * beta_m;
	const double d = u_f + rho * std::sin(beta_m) + e * std::cos(beta_m);
	const double h = rho * (1.0 - std::cos(beta_m)) + e * std::sin(beta_m);
	return {beta_m, d, h, false, w_lip};
}

} // namespace sjezd
