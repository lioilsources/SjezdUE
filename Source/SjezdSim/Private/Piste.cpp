#pragma STDC FP_CONTRACT OFF
#include "SjezdSim/Piste.h"
#include "SjezdSim/Const.h"
#include <cassert>
#include <iterator>

namespace sjezd {

Piste::Piste() : frame(SKI_RECIPE, std::size(SKI_RECIPE)) {
	for (const GateDef& g : SKI_GATES) {
		const TrackFrame::Seg* seg = frame.find(g.seg);
		assert(seg);
		gates.push_back({seg->s0 + g.f * seg->L, g.uc, g.hw});
	}
	for (const TrackFrame::Seg& seg : frame.segs()) {
		if (seg.d.lip) lips.push_back(seg.s0);
	}
	s_fin = frame.s_of(SKI_FINISH);
	pts_.push_back({0.0, 0.0});
	for (const Gate& g : gates) pts_.push_back({g.s, g.uc});
	pts_.push_back({s_fin, 0.0});
	pts_.push_back({frame.length(), 0.0});
}

double Piste::line(double s) const {
	for (size_t i = 0; i + 1 < pts_.size(); ++i) {
		if (s <= pts_[i + 1].s) {
			const Pt& a = pts_[i];
			const Pt& b = pts_[i + 1];
			return lerp(a.u, b.u, smooth((s - a.s) / (b.s - a.s)));
		}
	}
	return 0.0;
}

double Piste::surface_y(double s, double u) const {
	return frame.yc(s) - u * std::tan(frame.prop(Prop::cf, s) * D2R);
}

} // namespace sjezd
