#pragma STDC FP_CONTRACT OFF
#include "SjezdSim/Bot.h"
#include "SjezdSim/Const.h"

namespace sjezd {

Input SkiBot::ctrl(const SkiState& st) {
	const TrackFrame& frame = piste_.frame;
	const double s = st.s, u = st.u, v = st.v, psi = st.psi;
	const double La = clamp(v * 0.8, 12.0, 35.0);
	const double ut = piste_.line(s + La);
	const double psi_des = std::atan2(ut - u, La);
	const double kap = frame.kappa(dmin(s + La * 0.3, frame.length() - 1));
	const double s_dot = v * std::cos(psi) / (1.0 + kap * u);
	const double omega = (psi_des - psi) / 0.45 - kap * s_dot;
	const double th = frame.theta(s);
	const double cf = frame.prop(Prop::cf, s) * D2R;
	double a_des = omega * v - G * std::cos(th) * std::sin(cf);
	const double grip = frame.prop(Prop::grip, s);
	const double vs = v * std::cos(psi);
	const double a_n = dmax(0.0, G * std::cos(th) * std::cos(cf) - vs * vs * frame.dtheta(s));
	// tuck whenever its limit is enough
	const double lim_t = 0.85 * dmin(ski_hold(p_, 1.0, a_n, grip), v * v / (p_.R_sc * std::cos(p_.phi_tuck * D2R)));
	const bool tuck = std::fabs(a_des) < lim_t;
	const double post = tuck ? 1.0 : 0.0;
	const double lim = 0.92 * dmin(ski_hold(p_, post, a_n, grip), v * v / (p_.R_sc * std::cos(lerp(p_.phi_up, p_.phi_tuck, post) * D2R)));
	a_des = clamp(a_des, -lim, lim);
	const double A = lerp(p_.A_up, p_.A_tuck, post);
	const double cx = sign(a_des) * std::pow(std::fabs(a_des) / A, 1.0 / 1.3);
	// prejump: once, 0.30 s before the lip
	Input out;
	for (size_t i = 0; i < piste_.lips.size(); ++i) {
		const double dt = (piste_.lips[i] - s) / dmax(v, 1.0);
		if (!(fired_ & (1u << i)) && 0.0 < dt && dt <= 0.30) {
			fired_ |= 1u << i;
			out.prejump = true;
		}
	}
	out.cx = clamp(cx, -1, 1);
	out.cy = tuck ? 1.0 : 0.0;
	return out;
}

Input sled_bot(const SledSim& sim, const SledState& st, bool aero) {
	const TrackFrame& frame = sim.trough.frame;
	const SledBotParams& bot = sled_params(sim.kind).bot;
	const double s = st.s, v = st.vs;
	const double sa = dmin(s + v * bot.look, frame.length() - 1.0);
	const double kap = frame.kappa(sa);
	const double b = frame.bank(sa);
	const double rho = frame.prop(Prop::rho, sa, 0.0);
	const double out = sign(kap);
	const double a_c = v * v * std::fabs(kap);
	const double beta_eq = dmin(std::atan2(a_c, G * std::cos(frame.theta(sa))), 0.97 * dmin(1.0, 2.0 * b) * ICE.beta_top);
	const double w_t = b <= 0.0 ? 0.0 : ICE.u_f * dmin(1.0, beta_eq * 8) + rho * beta_eq * bot.low;
	const double u_t = out * w_t;
	Input in;
	in.cx = clamp(bot.kp * (u_t - st.u) - bot.kd * st.vu, -1.0, 1.0);
	in.cy = aero ? aero_dir(sim.kind) : 0.0;
	return in;
}

} // namespace sjezd
