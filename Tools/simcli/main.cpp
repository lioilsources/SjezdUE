// Standalone program over SjezdSim, no engine.
//   simcli --json         all 18 golden runs, same shape as sjezd_refsim.py --json
//   simcli --run <name>   a single run
//   simcli --hash         state fingerprint of every run (to compare with the engine build)
//   simcli --selftest     core tests
#include "SjezdSim/Const.h"
#include "SjezdSim/Run.h"
#include "tests.h"
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

using namespace sjezd;

/** Python: json.dumps(round(x, digits)). */
static std::string num(double x, int digits) {
	char buf[64];
	std::snprintf(buf, sizeof buf, "%.*f", digits, x);
	std::string r = buf;
	while (r.back() == '0' && r[r.size() - 2] != '.') r.pop_back();
	return r;
}

static std::string crash_text(const Crash& c) {
	char buf[96];
	switch (c.kind) {
	case CrashKind::None: return "null";
	case CrashKind::Net: std::snprintf(buf, sizeof buf, "\"sit u=%.1f s=%.0f\"", c.u, c.s); break;
	case CrashKind::Landing: std::snprintf(buf, sizeof buf, "\"dopad v_imp=%.1f\"", c.v); break;
	case CrashKind::Flip: std::snprintf(buf, sizeof buf, "\"prevraceni na hrane s=%.0f vw=%.1f\"", c.s, c.v); break;
	case CrashKind::Wall: std::snprintf(buf, sizeof buf, "\"naraz s=%.0f vw=%.1f\"", c.s, c.v); break;
	case CrashKind::InnerWall: std::snprintf(buf, sizeof buf, "\"naraz vnitrni s=%.0f vw=%.1f\"", c.s, c.v); break;
	case CrashKind::WallFall: std::snprintf(buf, sizeof buf, "\"pad ze steny s=%.0f\"", c.s); break;
	}
	return buf;
}

template <class State>
static std::string splits_text(const State& st) {
	if (st.n_splits == 0) return "[]";
	std::string r = "[";
	for (int i = 0; i < st.n_splits; ++i) r += (i ? ",\n   " : "\n   ") + num(st.splits[i], 2);
	return r + "\n  ]";
}

static std::string jumps_text(const SkiState& st) {
	if (st.n_jumps == 0) return "[]";
	std::string r = "[";
	for (int i = 0; i < st.n_jumps; ++i) {
		const Jump& j = st.jumps[i];
		r += std::string(i ? "," : "") + "\n   {\n    \"s\": " + num(j.s, 1) + ",\n    \"length\": " + num(j.length, 1)
			+ ",\n    \"air\": " + num(j.air, 2) + ",\n    \"v_imp\": " + num(j.v_imp, 2) + ",\n    \"pre\": " + num(j.pre, 1) + "\n   }";
	}
	return r + "\n  ]";
}

static std::string run_text(const RunResult& r) {
	std::string o = std::string(" \"") + r.name + "\": {\n";
	auto field = [&o](const char* k, const std::string& v, bool last = false) {
		o += std::string("  \"") + k + "\": " + v + (last ? "\n" : ",\n");
	};
	auto common = [&](const auto& st, double time, double v) {
		field("finished", st.finished ? "true" : "false");
		field("crash", crash_text(st.crash));
		field("time", num(time, 3));
		field("splits", splits_text(st));
		field("vmax", num(st.vmax * 3.6, 1));
		field("v_fin", num(v * 3.6, 1));
		field("gmax", num(st.gmax, 2));
	};
	if (r.ski) {
		const SkiState& st = r.skiState;
		common(st, st.t, st.v);
		field("missed", std::to_string(st.missed));
		field("jumps", jumps_text(st), true);
	} else {
		const SledState& st = r.sledState;
		common(st, st.t - st.t_clock, st.vs);
		field("hits", std::to_string(st.hits));
		field("lip_hits", std::to_string(st.lip_hits));
		field("beta_max", num(st.beta_max / D2R, 1));
		field("v_clock", num(st.v_clock * 3.6, 1), true);
	}
	return o + " }";
}

int main(int argc, char** argv) {
	const std::string cmd = argc > 1 ? argv[1] : "";
	if (cmd == "--selftest") return selftest();
	const Piste piste;
	const Trough trough;
	if (cmd == "--json") {
		std::puts("{");
		for (int i = 0; i < GOLDEN_RUNS; ++i) {
			std::printf("%s%s\n", run_text(run_golden(i, piste, trough)).c_str(), i + 1 < GOLDEN_RUNS ? "," : "");
		}
		std::puts("}");
		return 0;
	}
	if (cmd == "--hash") {
		for (int i = 0; i < GOLDEN_RUNS; ++i) {
			std::printf("%s %016" PRIx64 "\n", golden_name(i), fingerprint(run_golden(i, piste, trough)));
		}
		return 0;
	}
	if (cmd == "--run" && argc > 2) {
		for (int i = 0; i < GOLDEN_RUNS; ++i) {
			if (std::strcmp(golden_name(i), argv[2]) == 0) {
				std::printf("{\n%s\n}\n", run_text(run_golden(i, piste, trough)).c_str());
				return 0;
			}
		}
		std::fprintf(stderr, "unknown run %s\n", argv[2]);
		return 1;
	}
	std::fputs("usage: simcli --json | --run <name> | --hash | --selftest\n", stderr);
	return 2;
}
