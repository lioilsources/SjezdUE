// Core tests that need no engine.
#include "tests.h"
#include "SjezdSim/Const.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <new>

using namespace sjezd;

static long allocations = 0;
void* operator new(size_t n) {
	++allocations;
	return std::malloc(n);
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }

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

static int failed = 0, passed = 0;
static void ok(bool cond, const char* what, double got = 0.0, double want = 0.0) {
	if (cond) {
		++passed;
		return;
	}
	++failed;
	std::printf("FAIL %s (got %.6f, want %.6f)\n", what, got, want);
}
static void near(double got, double want, double tol, const char* what) { ok(std::fabs(got - want) <= tol, what, got, want); }

struct Row {
	double s0, L;
};

// tables of spec ch. 5 and 7 (not generated: they check the whole chain refsim -> Spec.gen.h -> frame)
static const Row PISTE_ROWS[] = {{0, 15}, {15, 110}, {125, 45}, {170, 12}, {182, 80}, {262, 96.3}, {358.3, 160.5}, {518.8, 150},
	{668.8, 108.5}, {777.3, 108.5}, {885.9, 190}, {1075.9, 14}, {1089.9, 60}, {1149.9, 82.4}, {1232.2, 60}, {1292.2, 140}};
static const Row TROUGH_ROWS[] = {{0, 50}, {50, 30}, {80, 30.8}, {110.8, 20}, {130.8, 65.8}, {196.6, 30}, {226.6, 131.1}, {357.7, 35},
	{392.7, 56.7}, {449.4, 56.7}, {506, 51.4}, {557.4, 60}, {617.4, 113}, {730.4, 30}, {760.4, 106.3}, {866.7, 50}, {916.7, 86.6},
	{1003.4, 40}, {1043.4, 130}};
static const double GATE_ROWS[][3] = {{75.5, 0, 6}, {152, 0, 6}, {242, -3, 6}, {310.2, 10, 5.5}, {406.5, -9, 5.5}, {473.9, -9, 5.5},
	{563.8, -5, 5}, {638.8, -6, 5}, {723.1, -9.5, 5.5}, {831.6, 9.5, 5.5}, {933.4, 0, 4.5}, {1037.9, 0, 4.5}, {1191, -6, 6}, {1268.2, 0, 7}};

template <size_t N>
static void table(const TrackFrame& f, const Row (&rows)[N], const char* what) {
	ok(f.segs().size() == N, what, double(f.segs().size()), double(N));
	for (size_t i = 0; i < N && i < f.segs().size(); ++i) {
		near(f.segs()[i].s0, rows[i].s0, 0.1, what);
		near(f.segs()[i].L, rows[i].L, 0.1, what);
	}
}

static void test_tracks(const Piste& piste, const Trough& trough) {
	table(piste.frame, PISTE_ROWS, "piste table");
	table(trough.frame, TROUGH_ROWS, "trough table");
	ok(piste.gates.size() == std::size(GATE_ROWS), "gate count");
	for (size_t i = 0; i < piste.gates.size() && i < std::size(GATE_ROWS); ++i) {
		near(piste.gates[i].s, GATE_ROWS[i][0], 0.1, "gate s");
		near(piste.gates[i].uc, GATE_ROWS[i][1], 1e-9, "gate u");
		near(piste.gates[i].hw, GATE_ROWS[i][2], 1e-9, "gate half width");
	}
	near(-piste.frame.yc(piste.s_fin), 359.0, 1.0, "piste drop");
	near(trough.s_fin - ICE_CLOCK, 1028.0, 0.5, "trough timed length");
	// left bends grow psi
	const TrackFrame::Seg* k = piste.frame.find("Karusel");
	near((piste.frame.sample(k->s1).psi - piste.frame.sample(k->s0).psi) / D2R, 65.0, 0.5, "Karusel turns left");
	// K3 passes over R3 (spec ch. 7)
	const FrameSample a = trough.frame.sample(210), b = trough.frame.sample(374);
	ok(std::hypot(a.x - b.x, a.z - b.z) < 6.0, "bridge crossing", std::hypot(a.x - b.x, a.z - b.z), 0);
	near(a.y - b.y, 11.9, 0.3, "bridge height");
}

static void test_profile() {
	const double e = 1e-9;
	for (double rho : {3.0, 3.5, 3.8}) {
		for (int ib = 0; ib < 20; ++ib) {
			const double b = 0.05 * ib;
			const double q = dmin(1.0, 2.0 * b);
			for (double w : {ICE.u_f, ICE.u_f + rho * q * ICE.beta_top}) { // floor/arc and arc/ramp borders
				const TroughPoint l = trough_profile(w - e, b, rho, 0.7), r = trough_profile(w + e, b, rho, 0.7);
				near(l.d, r.d, 1e-6, "profile d continuous");
				near(l.h, r.h, 1e-6, "profile h continuous");
				near(l.beta, r.beta, 1e-6, "profile beta continuous");
			}
			for (int iw = -7; iw < 60; ++iw) { // b changes continuously along the track
				const TroughPoint l = trough_profile(0.1 * iw, b, rho, 0.7), r = trough_profile(0.1 * iw, b + e, rho, 0.7);
				ok(std::hypot(l.d - r.d, l.h - r.h) < 1e-6, "profile continuous in b", l.h, r.h);
			}
		}
	}
}

static void test_runs(const Piste& piste, const Trough& trough) {
	for (int i = 0; i < GOLDEN_RUNS; ++i) {
		const uint64_t h = fingerprint(run_golden(i, piste, trough));
		for (int n = 0; n < 2; ++n) ok(fingerprint(run_golden(i, piste, trough)) == h, "deterministic run");
	}
	const long before = allocations;
	for (int i = 0; i < GOLDEN_RUNS; ++i) run_golden(i, piste, trough);
	ok(allocations == before && before > 0, "no allocation in step", double(allocations - before), 0);
	// interpolated finish lies inside the last step
	const SkiState ski = run_golden(0, piste, trough).skiState;
	ok(ski.time_exact <= ski.t && ski.time_exact >= ski.t - DT, "ski finish interpolation", ski.time_exact, ski.t);
	const SledState bob = run_golden(6, piste, trough).sledState;
	near(bob.time_exact, bob.t - bob.t_clock, DT, "sled finish interpolation");
}

static void test_extras(const Piste& piste, const Trough& trough) {
	// net bounce: full right steering never ends in the net crash
	const SkiSim sim{piste, SKI, {true, true, true, true}};
	SkiState st = ski_start(SKI);
	Input right;
	right.cx = 1.0;
	while (!st.done) step(sim, st, right);
	ok(st.net_hits > 0 && st.crash.kind == CrashKind::None, "net bounce", st.net_hits, 1);
	// stabilisation: slower, bob ignores it
	for (SledKind kind : {SledKind::bob, SledKind::skeleton, SledKind::sane}) {
		const SledSim sled{trough, kind};
		SledState a = sled_start(sled), b = a;
		while (!a.done && a.s < 200.0) step(sled, a, sled_bot(sled, a));
		while (!b.done && b.s < 200.0) {
			Input inp = sled_bot(sled, b);
			inp.stab = true;
			step(sled, b, inp);
		}
		if (kind == SledKind::bob) ok(a.vs == b.vs && !b.stab, "bob has no stabilisation", b.vs, a.vs);
		else ok(b.vs < a.vs - 0.5 && b.stab, "stabilisation brakes", b.vs, a.vs);
	}
	ok(q8(1.0) == 1.0 && q8(-1.0) == -1.0 && q8(0.0) == 0.0 && q8(2.0) == 1.0, "q8");
}

int selftest() {
	const Piste piste;
	const Trough trough;
	test_tracks(piste, trough);
	test_profile();
	test_runs(piste, trough);
	test_extras(piste, trough);
	std::printf("selftest: %d passed, %d failed\n", passed, failed);
	return failed ? 1 : 0;
}
