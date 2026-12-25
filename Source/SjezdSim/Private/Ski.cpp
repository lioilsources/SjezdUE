// Keep the order of operations line by line with refsim; reordering changes rounding.
#pragma STDC FP_CONTRACT OFF
#include "SjezdSim/Ski.h"
#include "SjezdSim/Const.h"

namespace sjezd {

SkiState ski_start(const SkiParams& p_, double pushes) {
	SkiState st;
	st.v = p_.v0 + p_.push * pushes;
	return st;
}

double ski_hold(const SkiParams& p_, double post, double a_n, double grip) {
	return lerp(p_.H_up, p_.H_tuck, post) * grip * clamp(a_n / G, 0.3, 1.6);
}

void step(const SkiSim& sim, SkiState& st, const Input& inp) {
	if (st.done) return;
	const TrackFrame& frame = sim.piste.frame;
	const SkiParams& p_ = sim.p_;
	const SkiAssists& as = sim.assists;
	const double s_fin = sim.piste.s_fin;
	double s = st.s, u = st.u, v = st.v, psi = st.psi;
	const double th = frame.theta(s);
	const double kap = frame.kappa(s);
	const double cf = frame.prop(Prop::cf, s) * D2R;
	const double W = frame.prop(Prop::W, s);
	const double grip = frame.prop(Prop::grip, s);
	// posture and centre of mass
	const double tgt = clamp(inp.cy, 0.0, 1.0);
	st.post += clamp(tgt - st.post, -DT / p_.t_post, DT / p_.t_post);
	const double post = st.post;
	const double rate = lerp(p_.rate_up, p_.rate_tuck, post);
	st.cx += clamp(inp.cx - st.cx, -rate * DT, rate * DT);
	const double cx = st.cx;
	if (inp.prejump) st.pre_t = st.t;
	if (!st.air) {
		const double vs = v * std::cos(psi);
		double a_n = G * std::cos(th) * std::cos(cf) - vs * vs * frame.dtheta(s);
		if (a_n <= 0.0 && v > 8.0 && st.t - st.land_t > 0.25 && !st.absorbing) {
			// lip: take off at once without a prejump, with one the skier absorbs the edge
			const double dtp = st.t - st.pre_t;
			st.pre_q = (0.15 <= dtp && dtp <= 0.45) ? 1.0 : ((0.05 <= dtp && dtp <= 0.60) ? 0.5 : 0.0);
			if (as.autoPrejump) st.pre_q = dmax(st.pre_q, 0.8);
			st.absorb_th = th + st.pre_q * p_.prejump_deg * D2R;
			st.absorbing = true;
		}
		if (st.absorbing && (th >= st.absorb_th || frame.dtheta(s) <= 0.0)) {
			if (a_n <= 0.0) {
				st.air = true;
				st.vh = v * std::cos(th);
				st.vy = -v * std::sin(th);
				st.y_air = frame.yc(s) - u * std::tan(cf) + 0.02;
				st.jump_s0 = s;
				st.jump_t0 = st.t;
			}
			st.absorbing = false;
		}
		if (!st.air) {
			a_n = dmax(a_n, 0.0);
			const double hold = ski_hold(p_, post, a_n, grip);
			const double r_min = p_.R_sc * std::cos(lerp(p_.phi_up, p_.phi_tuck, post) * D2R);
			const double carve = dmin(hold, v * v / r_min);
			double a_cmd = sign(cx) * std::pow(std::fabs(cx), 1.3) * lerp(p_.A_up, p_.A_tuck, post);
			if (as.clampSkid) a_cmd = clamp(a_cmd, -0.97 * carve, 0.97 * carve);
			double skid, a_lat;
			if (std::fabs(a_cmd) > carve) {
				skid = clamp((std::fabs(a_cmd) - carve) / dmax(carve, 0.1), 0.0, 1.0);
				a_lat = sign(a_cmd) * dmin(std::fabs(a_cmd), carve * p_.over);
			} else {
				skid = 0.0;
				a_lat = a_cmd;
			}
			const double a_gam = G * std::cos(th) * std::sin(cf);
			const double omega = (a_lat + a_gam) / dmax(v, 3.0);
			const double s_dot = v * std::cos(psi) / (1.0 + kap * u);
			const bool off = std::fabs(u) > W / 2.0;
			const double mu = off ? p_.mu_off : p_.mu;
			const double CdA = lerp(p_.CdA_up, p_.CdA_tuck, post);
			const double drag = RHO * CdA / (2.0 * p_.m) * v * v;
			const double a_long = (G * std::sin(th) * std::cos(psi) + a_gam * std::sin(psi)
				- mu * a_n - drag - p_.k_carve * std::fabs(a_lat)
				- p_.k_skid * skid * carve - inp.brake * p_.a_brake);
			v = dmax(v + a_long * DT, 0.5);
			psi += (omega + kap * s_dot) * DT;
			u += v * std::sin(psi) * DT;
			s += s_dot * DT;
			const double g_load = std::hypot(a_n, a_lat) / G;
			st.gmax = dmax(st.gmax, g_load);
			st.a_n = a_n;
			st.a_lat = a_lat;
			st.skid = skid;
			st.g_load = g_load;
			st.off = off;
			if (std::fabs(u) > W / 2.0 + p_.off_margin) {
				if (as.netBounce) {
					u = sign(u) * (W / 2.0);
					v = 8.0;
					psi = 0.0;
					st.net_hits += 1;
				} else {
					st.crash = {CrashKind::Net, s, u, v};
					st.done = true;
					return;
				}
			}
		}
	}
	if (st.air) {
		const double sp = std::hypot(st.vh, st.vy);
		const double ad = RHO * p_.CdA_air / (2.0 * p_.m) * sp;
		st.vh -= ad * st.vh * DT;
		st.vy -= (G + ad * st.vy) * DT;
		st.y_air += st.vy * DT;
		const double s_dot = st.vh * std::cos(psi) / (std::cos(th) * (1.0 + kap * u));
		psi += kap * s_dot * DT;
		u += st.vh * std::sin(psi) * DT;
		s += s_dot * DT;
		st.a_n = st.a_lat = st.skid = st.g_load = 0.0;
		const double y_g = sim.piste.surface_y(s, u);
		if (st.y_air <= y_g) {
			const double ths = frame.theta(s);
			const double v_t = st.vh * std::cos(ths) - st.vy * std::sin(ths);
			const double v_imp = dmax(0.0, -(st.vh * std::sin(ths) + st.vy * std::cos(ths)));
			v = v_t * (1.0 - p_.c_land * clamp(v_imp / 8.0, 0.0, 1.0));
			st.air = false;
			st.land_t = st.t;
			if (st.n_jumps < MAX_JUMPS) {
				st.jumps[st.n_jumps++] = {st.jump_s0, s - st.jump_s0, st.t - st.jump_t0, v_imp, st.pre_q};
			}
			if (v_imp > p_.v_imp_crash && !as.softLanding) {
				st.crash = {CrashKind::Landing, s, u, v_imp};
				st.done = true;
				return;
			}
		}
	}
	st.t += DT;
	st.steps += 1;
	const int n_gates = static_cast<int>(sim.piste.gates.size());
	while (st.gi < n_gates && s >= sim.piste.gates[st.gi].s) {
		const Gate& g = sim.piste.gates[st.gi];
		if (std::fabs(u - g.uc) > g.hw) st.missed += 1;
		st.gi += 1;
	}
	while (st.n_splits < MAX_SPLITS && s >= s_fin * (0.25 * (st.n_splits + 1))) {
		st.splits[st.n_splits++] = st.t;
	}
	st.vmax = dmax(st.vmax, v);
	const double s_prev = st.s;
	st.s = s;
	st.u = u;
	st.v = v;
	st.psi = psi;
	if (s >= s_fin) {
		st.finished = st.done = true;
		st.time_exact = st.t - DT + DT * (s_fin - s_prev) / (s - s_prev);
	} else if (st.t >= T_LIMIT) {
		st.done = true;
	}
}

} // namespace sjezd
