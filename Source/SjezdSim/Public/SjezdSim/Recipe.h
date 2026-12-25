// Shapes of the data generated from refsim into Spec.gen.h. Field names as in refsim.
#pragma once

namespace sjezd {

/** One track segment; properties a segment does not set carry the track defaults. Angles in degrees. */
struct Segment {
	const char* name;
	bool turn;        // T (arc) or S (straight)
	double L;         // straight only, arcs derive it from R, deg and ramp
	double g0, g1;    // slope at both ends
	double R, deg, ramp;
	double W, cf, grip; // piste
	bool lip;
	double rho;       // trough
};

struct GateDef {
	const char* seg;
	double f, uc, hw; // position in the segment 0..1, centre u, half width
};

struct SkiParams {
	double m, mu, CdA_up, CdA_tuck, CdA_air, A_up, A_tuck, H_up, H_tuck, R_sc, phi_up, phi_tuck;
	double k_carve, k_skid, over, rate_up, rate_tuck, t_post, a_brake, mu_off, off_margin, prejump_deg;
	double v_imp_crash, c_land, v0, push;
};

struct IceParams {
	double u_f, beta_top, W, e_wall, c_hit, c_hit_min;
};

struct SledBotParams {
	double kp, kd, low, look;
};

struct SledParams {
	double m, half, mu, CdA, CdA_aero, A_steer, eta, c_lat, tau, v_flip, v_crash;
	bool pull;        // luge start (pull_v, paddles) instead of the running start (push_a, load zone)
	double push_a, push_cap, load_s0, load_s1;
	double pull_v, paddle_dv, paddles;
	SledBotParams bot;
};

} // namespace sjezd
