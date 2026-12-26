// Uniform wrapper around the two simulations for the session, camera and HUD. Bot start only (plan ch. 9.5).
#pragma once

#include "CoreMinimal.h"
#include "SjezdSim/Bot.h"
#include "SjezdSim/Run.h"

enum class ESjezdDiscipline : uint8 { Sjezd, Bob, Skeleton, Sane };
constexpr int32 SJEZD_DISCIPLINES = 4;

struct SJEZDGAME_API FSjezdTracks
{
	sjezd::Piste Piste;
	sjezd::Trough Trough;
	/** Immutable, shared by everything. */
	static const FSjezdTracks& Get();
	const sjezd::TrackFrame& Frame(ESjezdDiscipline D) const { return D == ESjezdDiscipline::Sjezd ? Piste.frame : Trough.frame; }
	double Finish(ESjezdDiscipline D) const { return D == ESjezdDiscipline::Sjezd ? Piste.s_fin : Trough.s_fin; }
};

/** Player input for one step, before the discipline gives the button a meaning. */
struct FSjezdInput
{
	double Cx = 0.0, Cy = 0.0;
	bool bAction = false;
};

/** Interpolatable pose for rendering. Lat, Psi, Beta are positive to the right of the axis. Metres, radians. */
struct FSjezdPose
{
	double S = 0.0, Lat = 0.0;
	/** Piste: absolute height. Trough: height above the floor along the axis normal. */
	double Y = 0.0;
	double Beta = 0.0, Psi = 0.0, V = 0.0, Post = 0.0, Lean = 0.0, Cx = 0.0, Vh = 0.0, Vy = 0.0;
	bool bAir = false;

	static FSjezdPose Lerp(const FSjezdPose& A, const FSjezdPose& B, double T);
};

enum class ESjezdStatus : uint8 { Finish, Crash, Dnf };

struct FSjezdResult
{
	ESjezdStatus Status = ESjezdStatus::Finish;
	/** Official time, penalties included [s]. */
	double Time = 0.0;
	double Penalty = 0.0;
	/** Where the run ended [m]. */
	double S = 0.0;
	sjezd::CrashKind Crash = sjezd::CrashKind::None;
};

/** Numbers for the HUD. */
struct FSjezdLive
{
	double Time = 0.0, G = 1.0, Vmax = 0.0, Gmax = 0.0;
	TArray<double, TInlineAllocator<sjezd::MAX_SPLITS>> Splits;
	TArray<double, TInlineAllocator<sjezd::MAX_JUMPS>> Jumps;
	int32 GatesPassed = 0, Gates = 0, Missed = 0, Hits = 0;
	/** For the feel only: grip of the surface, skid and brake 0..1, lateral acceleration [m/s^2]. */
	double Grip = 1.0, Skid = 0.0, Brake = 0.0, ALat = 0.0;
	/** Seconds since the last wall touch and its speed across [m/s], + to the right. */
	double HitAge = 99.0, HitV = 0.0;
	bool bSkid = false, bAir = false, bPushing = false, bStab = false, bHit = false;
};

class FSjezdRun
{
public:
	FSjezdRun(ESjezdDiscipline InDiscipline, bool bInAssisted);
	UE_NONCOPYABLE(FSjezdRun);

	void Step(const FSjezdInput& In);
	/** One step ridden by the reference rider. */
	void StepBot();
	/** What the reference rider would do now. */
	sjezd::Input Advice() { return IsSki() ? Bot.ctrl(Ski) : sjezd::sled_bot(SledSim, Sled); }
	/** Rolls on behind the finish with automatic braking. */
	void Outrun(double Dt, bool bBrake);

	bool Done() const { return bDnf || (IsSki() ? Ski.done : Sled.done); }
	FSjezdPose Pose() const;
	FSjezdLive Live() const;
	FSjezdResult Result() const;

private:
	bool IsSki() const { return Discipline == ESjezdDiscipline::Sjezd; }
	FSjezdPose TroughPose(double S, double U) const;
	void Advance(const sjezd::Input& In);

	const ESjezdDiscipline Discipline;
	const bool bAssisted;
	const FSjezdTracks& Tracks;
	sjezd::SkiSim SkiSim;
	sjezd::SledSim SledSim;
	sjezd::SkiBot Bot;
	sjezd::SkiState Ski;
	sjezd::SledState Sled;
	/** Aero posture of the sled rider, only for the view; the core applies cy at once. */
	double SledPost = 0.0;
	double SkiBrake = 0.0;
	bool bPrevAction = false;
	bool bDnf = false;
	TOptional<FSjezdPose> Rolling;
};
