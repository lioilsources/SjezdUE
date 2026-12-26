#include "Play/SjezdRun.h"

#include "SjezdSim/Const.h"

namespace SjezdRunConst
{
	/** Automatic braking after the finish [m/s^2], and with the bob brake held. */
	constexpr double OutrunDecel = 6.0, OutrunBrake = 12.0;
	/** Assisted mode: a missed gate costs this much; in Manual it ends the run. */
	constexpr double GatePenalty = 1.5;
	/** Time from the normal to the aero posture on the sleds [s]. */
	constexpr double SledPostT = 0.35;
}

const FSjezdTracks& FSjezdTracks::Get()
{
	static const FSjezdTracks Tracks;
	return Tracks;
}

FSjezdPose FSjezdPose::Lerp(const FSjezdPose& A, const FSjezdPose& B, double T)
{
	FSjezdPose P = B;
	for (double FSjezdPose::* M : {&FSjezdPose::S, &FSjezdPose::Lat, &FSjezdPose::Y, &FSjezdPose::Beta, &FSjezdPose::Psi, &FSjezdPose::V,
			&FSjezdPose::Post, &FSjezdPose::Lean, &FSjezdPose::Cx, &FSjezdPose::Vh, &FSjezdPose::Vy})
	{
		P.*M = FMath::Lerp(A.*M, B.*M, T);
	}
	return P;
}

static sjezd::SledKind SledKindOf(ESjezdDiscipline D)
{
	return D == ESjezdDiscipline::Bob ? sjezd::SledKind::bob : D == ESjezdDiscipline::Skeleton ? sjezd::SledKind::skeleton : sjezd::SledKind::sane;
}

FSjezdRun::FSjezdRun(ESjezdDiscipline InDiscipline, bool bInAssisted)
	: Discipline(InDiscipline), bAssisted(bInAssisted), Tracks(FSjezdTracks::Get())
	, SkiSim{Tracks.Piste, sjezd::SKI, {bInAssisted, bInAssisted, bInAssisted, bInAssisted}}
	, SledSim{Tracks.Trough, SledKindOf(InDiscipline), bInAssisted}
	, Bot(Tracks.Piste, sjezd::SKI)
	, Ski(sjezd::ski_start(sjezd::SKI))
	, Sled(sjezd::sled_start(SledSim))
{
}

void FSjezdRun::Advance(const sjezd::Input& In)
{
	if (IsSki())
	{
		sjezd::step(SkiSim, Ski, In);
		SkiBrake = In.brake;
		bDnf = !bAssisted && Ski.missed > 0;
		return;
	}
	sjezd::step(SledSim, Sled, In);
	const double Aero = Sled.pushing ? 0.0 : sjezd::clamp(In.cy * sjezd::aero_dir(SledSim.kind), 0.0, 1.0);
	const double Max = sjezd::DT / SjezdRunConst::SledPostT;
	SledPost += FMath::Clamp(Aero - SledPost, -Max, Max);
}

void FSjezdRun::Step(const FSjezdInput& In)
{
	if (Done()) return;
	sjezd::Input I;
	I.cx = In.Cx;
	I.cy = In.Cy;
	if (IsSki())
	{
		I.brake = FMath::Max(-In.Cy, 0.0);
		I.prejump = In.bAction && !bPrevAction;
		bPrevAction = In.bAction;
		if (bAssisted) I = sjezd::with_guide(I, Bot.ctrl(Ski));
	}
	else
	{
		I.stab = In.bAction;
	}
	Advance(I);
}

void FSjezdRun::StepBot()
{
	if (Done()) return;
	Advance(Advice());
}

FSjezdPose FSjezdRun::TroughPose(double S, double U) const
{
	const sjezd::TrackFrame& Frame = Tracks.Trough.frame;
	const double Out = sjezd::sign(Frame.kappa(S));
	const sjezd::TroughPoint T = sjezd::trough_profile(U * Out, Frame.bank(S), Frame.prop(sjezd::Prop::rho, S, 0.0), sjezd::ICE.W / 2.0);
	FSjezdPose P;
	P.S = S;
	P.Lat = Out * T.d;
	P.Y = T.h;
	P.Beta = Out * T.beta;
	P.Psi = FMath::Atan2(Sled.vu, Sled.vs);
	P.V = FMath::Sqrt(Sled.vs * Sled.vs + Sled.vu * Sled.vu);
	P.Post = SledPost;
	P.Cx = Sled.cx;
	return P;
}

FSjezdPose FSjezdRun::Pose() const
{
	if (Rolling) return *Rolling;
	if (!IsSki()) return TroughPose(Sled.s, Sled.u);
	FSjezdPose P;
	P.S = Ski.s;
	P.Lat = Ski.u;
	P.Y = Ski.air ? Ski.y_air : Tracks.Piste.surface_y(Ski.s, Ski.u);
	P.Psi = Ski.psi;
	P.V = Ski.air ? FMath::Sqrt(Ski.vh * Ski.vh + Ski.vy * Ski.vy) : Ski.v;
	P.Post = Ski.post;
	P.Lean = FMath::Atan2(Ski.a_lat, sjezd::G);
	P.Cx = Ski.cx;
	P.Vh = Ski.vh;
	P.Vy = Ski.vy;
	P.bAir = Ski.air;
	return P;
}

void FSjezdRun::Outrun(double Dt, bool bBrake)
{
	const FSjezdPose Old = Pose();
	const double V = FMath::Max(0.0, Old.V - (bBrake ? SjezdRunConst::OutrunBrake : SjezdRunConst::OutrunDecel) * Dt);
	const double S = FMath::Min(Old.S + V * Dt, Tracks.Frame(Discipline).length() - 1.0);
	const double Ease = FMath::Exp(-2.0 * Dt);
	FSjezdPose P;
	if (IsSki())
	{
		P.S = S;
		P.Lat = Old.Lat * FMath::Exp(-0.8 * Dt);
		P.Y = Tracks.Piste.surface_y(S, P.Lat);
	}
	else
	{
		P = TroughPose(S, Old.Lat * FMath::Exp(-0.8 * Dt)); // the outrun is straight and flat, so lat = u
	}
	P.V = V;
	P.Cx = 0.0;
	P.Post = Old.Post * Ease;
	P.Psi = Old.Psi * Ease;
	P.Lean = Old.Lean * Ease;
	Rolling = P;
}

FSjezdLive FSjezdRun::Live() const
{
	FSjezdLive L;
	if (IsSki())
	{
		L.Time = Ski.finished ? Ski.time_exact : Ski.t;
		L.G = Ski.g_load;
		L.Vmax = Ski.vmax;
		L.Gmax = Ski.gmax;
		L.Splits.Append(Ski.splits.data(), Ski.n_splits);
		for (int32 I = 0; I < Ski.n_jumps; ++I) L.Jumps.Add(Ski.jumps[I].length);
		L.Gates = static_cast<int32>(Tracks.Piste.gates.size());
		L.Missed = Ski.missed;
		L.GatesPassed = Ski.gi - Ski.missed;
		L.bSkid = Ski.skid > 0.0;
		L.bAir = Ski.air;
		// behind the finish the rider brakes to a stop
		L.Grip = Tracks.Piste.frame.prop(sjezd::Prop::grip, Pose().S);
		L.Skid = Rolling ? 0.0 : Ski.skid;
		L.Brake = Rolling ? 0.6 : SkiBrake;
		L.ALat = Rolling ? 0.0 : Ski.a_lat;
		return L;
	}
	L.Time = Sled.finished ? Sled.time_exact : Sled.clock_on ? Sled.t - Sled.t_clock : 0.0;
	L.G = Sled.a_n / sjezd::G;
	L.Vmax = Sled.vmax;
	L.Gmax = Sled.gmax;
	L.Splits.Append(Sled.splits.data(), Sled.n_splits);
	L.Hits = Sled.hits;
	L.bPushing = Sled.pushing;
	L.bStab = Sled.stab;
	if (Sled.hits > 0 && !Rolling)
	{
		L.HitAge = Sled.t - Sled.hit_t;
		L.HitV = Sled.hit_v;
	}
	L.bHit = Sled.hits > 0 && Sled.t - Sled.hit_t < 0.4;
	return L;
}

FSjezdResult FSjezdRun::Result() const
{
	const sjezd::Crash& Crash = IsSki() ? Ski.crash : Sled.crash;
	const bool bFinished = IsSki() ? Ski.finished : Sled.finished;
	FSjezdResult R;
	R.S = IsSki() ? Ski.s : Sled.s;
	if (Crash.kind != sjezd::CrashKind::None)
	{
		R.Status = ESjezdStatus::Crash;
		R.S = Crash.s;
		R.Crash = Crash.kind;
	}
	else if (bDnf || !bFinished)
	{
		R.Status = ESjezdStatus::Dnf;
		if (bDnf) R.S = Tracks.Piste.gates[Ski.gi - 1].s;
	}
	else
	{
		R.Penalty = IsSki() && bAssisted ? SjezdRunConst::GatePenalty * Ski.missed : 0.0;
		R.Time = (IsSki() ? Ski.time_exact : Sled.time_exact) + R.Penalty;
	}
	return R;
}
