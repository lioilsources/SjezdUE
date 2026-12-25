// Keep the order of operations line by line with refsim; reordering changes rounding.
#pragma STDC FP_CONTRACT OFF
#include "SjezdSim/Sled.h"
#include "SjezdSim/Const.h"

namespace sjezd {

// held stabilisation, skeleton and luge only (spec ch. 8.2; not in refsim)
static constexpr double STAB_LAT = 3.0;
static constexpr double STAB_BRAKE = 1.5;

const SledParams& sled_params(SledKind kind) {
	switch (kind) {
	case SledKind::bob: return SLED_BOB;
	case SledKind::skeleton: return SLED_SKELETON;
	case SledKind::sane: break;
	}
	return SLED_SANE;
}

double aero_dir(SledKind kind) { return kind == SledKind::sane ? -1.0 : 1.0; }

static double load_s(const SledParams& p_) { return p_.pull ? 0.0 : lerp(p_.load_s0, p_.load_s1, 0.6); }

static void hit(SledState& st, double& vs, double& vw, double out) {
	st.hit_t = st.t;
	st.hit_v = vw * out;
	vs *= 1.0 - dmax(ICE.c_hit_min, ICE.c_hit * std::fabs(vw));
	vw = -ICE.e_wall * vw;
	st.hits += 1;
}

SledState sled_start(const SledSim& sim) {
	const SledParams& p_ = sled_params(sim.kind);
	SledState st;
	if (p_.pull) st.vs = p_.pull_v * (0.7 + 0.3 * sim.start_q) + p_.paddles * p_.paddle_dv * sim.start_q;
	st.pushing = !p_.pull;
	return st;
}

void step(const SledSim& sim, SledState& st, const Input& inp) {
	if (st.done) return;
	const TrackFrame& frame = sim.trough.frame;
	const SledParams& p_ = sled_params(sim.kind);
	const double s_fin = sim.trough.s_fin;
	const double u_w = ICE.W / 2.0 - p_.half;
	const double k_d = RHO * p_.CdA / (2.0 * p_.m);
	const double k_a = RHO * p_.CdA_aero / (2.0 * p_.m);
	double s = st.s, vs = st.vs;
	const double u = st.u, vu = st.vu;
	const double th = frame.theta(s);
	const double kap = frame.kappa(s);
	const double b = frame.bank(s);
	const double rho = frame.prop(Prop::rho, s, 0.0);
	const double out = sign(kap);
	const bool pushing = s < load_s(p_);
	const double in_cx = pushing ? 0.0 : inp.cx;
	const double aero = pushing ? 0.0 : clamp(inp.cy * aero_dir(sim.kind), 0.0, 1.0);
	const bool stab = !pushing && inp.stab && sim.kind != SledKind::bob;
	st.cx += (clamp(in_cx, -1.0, 1.0) - st.cx) * dmin(1.0, DT / p_.tau);
	double w = u * out;
	double vw = vu * out;
	const TroughPoint tp = trough_profile(w, b, rho, u_w);
	const double beta = tp.beta, d = tp.d, w_lip = tp.w_lip;
	const double ak = std::fabs(kap);
	const double k_eff = ak / (1.0 + ak * d);
	const double a_c = vs * vs * k_eff;
	const double gp = G * std::cos(th);
	const double a_n = a_c * std::sin(beta) + gp * std::cos(beta) + (tp.on_arc ? vw * vw / rho : 0.0);
	const double sp = std::hypot(vs, vu);
	double steer = st.cx * out * p_.A_steer * dmin(1.0, a_n / G);
	if (sim.assisted) steer += clamp(-1.2 * vw, -1.0, 1.0) * p_.A_steer * 0.5;
	const double kdrag = lerp(k_d, k_a, aero);
	const double c_lat = stab ? p_.c_lat + STAB_LAT : p_.c_lat;
	const double a_w = a_c * std::cos(beta) - gp * std::sin(beta) + steer - c_lat * vw - p_.mu * a_n * vw / dmax(sp, 1.0);
	double a_s = (G * std::sin(th) - k_eff * vs * vw * std::cos(beta) - p_.mu * a_n * vs / dmax(sp, 1.0)
		- kdrag * sp * vs - p_.eta * std::fabs(steer));
	if (pushing) a_s += p_.push_a * sim.start_q * dmax(0.0, 1.0 - vs / p_.push_cap);
	if (stab) a_s -= STAB_BRAKE;
	vs = dmax(vs + a_s * DT, 0.3);
	vw += a_w * DT;
	w += vw * DT;
	s += vs / (1.0 + ak * d) * DT;
	// walls
	if (w > w_lip) {
		w = w_lip;
		if (vw > 0.0) {
			if (b > 0.5 && vw > p_.v_flip) st.crash = {CrashKind::Flip, s, w * out, vw};
			else if (b <= 0.5 && vw > p_.v_crash) st.crash = {CrashKind::Wall, s, w * out, vw};
			hit(st, vs, vw, out);
			if (b > 0.5) st.lip_hits += 1;
		}
	}
	if (w < -u_w) {
		w = -u_w;
		if (vw < 0.0) {
			if (-vw > p_.v_crash) st.crash = {CrashKind::InnerWall, s, w * out, -vw};
			hit(st, vs, vw, out);
		}
	}
	if (beta > 60 * D2R && a_n < 0.2 * G) st.crash = {CrashKind::WallFall, s, w * out, std::fabs(vw)};
	st.t += DT;
	st.steps += 1;
	const double s_prev = st.s;
	if (!st.clock_on && s >= ICE_CLOCK) {
		st.clock_on = true;
		st.t_clock = st.t;
		st.t_clock_exact = st.t - DT + DT * (ICE_CLOCK - s_prev) / (s - s_prev);
		st.v_clock = vs;
	}
	while (st.clock_on && st.n_splits < MAX_SPLITS && s >= ICE_CLOCK + (s_fin - ICE_CLOCK) * (0.25 * (st.n_splits + 1))) {
		st.splits[st.n_splits++] = st.t - st.t_clock;
	}
	st.vmax = dmax(st.vmax, sp);
	st.gmax = dmax(st.gmax, a_n / G);
	st.beta_max = dmax(st.beta_max, beta);
	st.a_n = a_n;
	st.beta = beta;
	st.pushing = pushing;
	st.stab = stab;
	st.s = s;
	st.u = w * out;
	st.vs = vs;
	st.vu = vw * out;
	if (st.crash.kind != CrashKind::None) {
		st.done = true;
	} else if (s >= s_fin) {
		st.finished = st.done = true;
		st.time_exact = st.t - DT + DT * (s_fin - s_prev) / (s - s_prev) - st.t_clock_exact;
	} else if (st.t >= T_LIMIT) {
		st.done = true;
	}
}

} // namespace sjezd
