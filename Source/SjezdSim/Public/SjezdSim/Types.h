// Values shared by both physics models.
#pragma once
#include <cstdint>

namespace sjezd {

/** Centre of mass and buttons for one step. */
struct Input {
	double cx = 0.0;      // -1 left .. +1 right
	double cy = 0.0;      // -1 back .. +1 forward
	double brake = 0.0;   // skier: braking skid 0..1
	bool prejump = false; // skier: pressed in this step
	bool stab = false;    // skeleton, luge: held stabilisation
};

enum class CrashKind : uint8_t { None, Net, Landing, Flip, Wall, InnerWall, WallFall };

struct Crash {
	CrashKind kind = CrashKind::None;
	double s = 0.0, u = 0.0;
	double v = 0.0; // impact speed
};

struct Jump {
	double s = 0.0, length = 0.0, air = 0.0, v_imp = 0.0, pre = 0.0;
};

constexpr int MAX_SPLITS = 3;
constexpr int MAX_JUMPS = 8;
constexpr double T_LIMIT = 180.0;

} // namespace sjezd
