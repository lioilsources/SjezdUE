// Scalar helpers, names as in refsim.
#pragma once
#include <cmath>

namespace sjezd {

constexpr double D2R = 3.141592653589793 / 180.0;

inline double clamp(double x, double a, double b) { return x < a ? a : (x > b ? b : x); }
inline double lerp(double a, double b, double t) { return a + (b - a) * t; }
inline double smooth(double t) {
	t = clamp(t, 0.0, 1.0);
	return t * t * (3.0 - 2.0 * t);
}
inline double sign(double x) { return x >= 0 ? 1.0 : -1.0; }
inline double dmin(double a, double b) { return b < a ? b : a; }
inline double dmax(double a, double b) { return b > a ? b : a; }
/** Input is quantised to int8 before it reaches the core (spec ch. 15.1). */
inline double q8(double x) { return std::round(clamp(x, -1.0, 1.0) * 127.0) / 127.0; }

} // namespace sjezd
