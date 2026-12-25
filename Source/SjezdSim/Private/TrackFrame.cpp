#pragma STDC FP_CONTRACT OFF
#include "SjezdSim/TrackFrame.h"
#include "SjezdSim/Const.h"
#include <cassert>
#include <cstring>

namespace sjezd {

TrackFrame::TrackFrame(const Segment* recipe, size_t n) {
	double s = 0.0;
	for (size_t i = 0; i < n; ++i) {
		Seg seg{recipe[i], recipe[i].L, 0.0, 0.0, 0.0};
		if (seg.d.turn) {
			const double dpsi = std::fabs(seg.d.deg) * D2R;
			const double arc = seg.d.R * dpsi;
			assert(arc > seg.d.ramp);
			seg.L = arc + seg.d.ramp;
			seg.kmax = std::copysign(1.0 / seg.d.R, seg.d.deg);
		}
		assert(i == 0 || std::fabs(segs_.back().d.g1 - seg.d.g0) < 1e-9);
		seg.s0 = s;
		s += seg.L;
		seg.s1 = s;
		segs_.push_back(seg);
	}
	length_ = s;
	const size_t count = static_cast<size_t>(std::ceil(s / DS)) + 1;
	pts_.reserve(count);
	double x = 0.0, y = 0.0, z = 0.0, psi = 0.0;
	for (size_t i = 0; i < count; ++i) {
		pts_.push_back({x, y, z, psi});
		const double sm = dmin(static_cast<double>(i) * DS + DS / 2, length_ - 1e-6);
		const double th = theta(sm);
		const double psi_mid = psi + kappa(sm) * DS / 2;
		x += std::cos(th) * std::cos(psi_mid) * DS;
		z += std::cos(th) * std::sin(psi_mid) * DS;
		y -= std::sin(th) * DS;
		psi += kappa(sm) * DS;
	}
}

size_t TrackFrame::seg_at(double s) const {
	// refsim keeps a cursor; a plain scan gives the same segment and leaves the frame immutable
	s = clamp(s, 0.0, length_ - 1e-6);
	size_t i = 0;
	while (segs_[i].s1 <= s) ++i;
	return i;
}

double TrackFrame::kappa(double s) const {
	const Seg& seg = segs_[seg_at(s)];
	if (!seg.d.turn) return 0.0;
	const double d = s - seg.s0;
	const double Lr = seg.d.ramp;
	const double L = seg.L;
	double f;
	if (d < Lr) f = d / Lr;
	else if (d > L - Lr) f = (L - d) / Lr;
	else f = 1.0;
	return seg.kmax * f;
}

double TrackFrame::bank(double s) const {
	const Seg& seg = segs_[seg_at(s)];
	if (!seg.d.turn) return 0.0;
	return clamp(std::fabs(kappa(s)) * seg.d.R, 0.0, 1.0);
}

double TrackFrame::theta(double s) const {
	const Seg& seg = segs_[seg_at(s)];
	const double f = (clamp(s, seg.s0, seg.s1) - seg.s0) / seg.L;
	return lerp(seg.d.g0, seg.d.g1, f) * D2R;
}

double TrackFrame::dtheta(double s) const {
	const Seg& seg = segs_[seg_at(s)];
	return (seg.d.g1 - seg.d.g0) * D2R / seg.L;
}

static double prop_of(const Segment& d, Prop key) {
	switch (key) {
	case Prop::W: return d.W;
	case Prop::cf: return d.cf;
	case Prop::grip: return d.grip;
	case Prop::rho: return d.rho;
	}
	return 0.0;
}

double TrackFrame::prop(Prop key, double s, double blend) const {
	const size_t i = seg_at(s);
	const Seg& seg = segs_[i];
	const double v = prop_of(seg.d, key);
	const double h = blend / 2.0;
	if (s - seg.s0 < h && i > 0) {
		return lerp(prop_of(segs_[i - 1].d, key), v, 0.5 + (s - seg.s0) / blend);
	}
	if (seg.s1 - s < h && i + 1 < segs_.size()) {
		return lerp(v, prop_of(segs_[i + 1].d, key), 0.5 - (seg.s1 - s) / blend);
	}
	return v;
}

double TrackFrame::yc(double s) const {
	const double f = clamp(s, 0.0, length_ - 1e-6) / DS;
	const size_t i = static_cast<size_t>(f);
	if (i + 1 >= pts_.size()) return pts_.back().y;
	return lerp(pts_[i].y, pts_[i + 1].y, f - static_cast<double>(i));
}

FrameSample TrackFrame::sample(double s) const {
	const double f = clamp(s, 0.0, length_ - 1e-6) / DS;
	const size_t i = static_cast<size_t>(f);
	if (i + 1 >= pts_.size()) return pts_.back();
	const double t = f - static_cast<double>(i);
	const FrameSample& a = pts_[i];
	const FrameSample& b = pts_[i + 1];
	return {lerp(a.x, b.x, t), lerp(a.y, b.y, t), lerp(a.z, b.z, t), lerp(a.psi, b.psi, t)};
}

const TrackFrame::Seg* TrackFrame::find(const char* name) const {
	for (const Seg& seg : segs_) {
		if (std::strcmp(seg.d.name, name) == 0) return &seg;
	}
	return nullptr;
}

double TrackFrame::s_of(const char* name) const {
	const Seg* seg = find(name);
	return seg ? seg->s0 : -1.0;
}

} // namespace sjezd
