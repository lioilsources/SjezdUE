// One run plus the Coach ghost, driven by the run state machine (plan ch. 9.2, 9.5). No engine objects.
#pragma once

#include "CoreMinimal.h"
#include "Play/SjezdRun.h"

enum class ESjezdPhase : uint8 { Ready, Countdown, Run, Outrun, Crash, Dnf };
enum class ESjezdEvent : uint8 { Beep, Go, Finish, Crash, Dnf };

/** Reference run of one discipline: poses every 1/30 s and the splits. */
struct FSjezdGhost
{
	static constexpr int32 StepsPerSample = 8;
	TArray<FSjezdPose> Trail;
	FSjezdLive Final;

	static FSjezdGhost Simulate(ESjezdDiscipline Discipline);
	FSjezdPose At(double Steps) const;
	bool Ended(double Steps) const { return Steps >= (Trail.Num() - 1) * StepsPerSample; }
};

class FSjezdSession
{
public:
	static constexpr int32 MaxStepsPerFrame = 8;
	static constexpr int32 CountdownBeeps = 3;
	static constexpr double CountdownGap = 0.6;
	/** Fade to white before the result card. */
	static constexpr double CrashFade = 0.6;

	FSjezdSession();

	/** Back to the start line. Tracks and ghosts are kept. */
	void Reset(ESjezdDiscipline InDiscipline, bool bInAssisted);
	/** READY -> COUNTDOWN. */
	void Go();
	/** Advances by a frame; Sample is called once per core step. Returns the number of steps. */
	int32 Tick(double Dt, TFunctionRef<FSjezdInput()> Sample);
	/** Bot rides from the start to S; the run is then live (tools). */
	void Seek(double S);

	/** Reference input for the current state (tools). */
	sjezd::Input Advice() { return Current->Advice(); }

	const FSjezdRun& Run() const { return *Current; }
	const FSjezdGhost& Ghost() const { return Ghosts[static_cast<int32>(Discipline)]; }
	FSjezdPose Pose() const { return FSjezdPose::Lerp(Prev, Cur, Alpha()); }
	FSjezdPose GhostPose() const { return Ghost().At(FMath::Max(0.0, RunSteps - 1 + Alpha())); }
	bool GhostVisible() const { return RunSteps > 0 && !Ghost().Ended(RunSteps); }
	/** 3, 2, 1, or 0 when not counting. */
	int32 Count() const;

	ESjezdDiscipline Discipline = ESjezdDiscipline::Sjezd;
	bool bAssisted = false;
	/** The reference rider steers instead of the player (tools). */
	bool bBot = false;
	ESjezdPhase Phase = ESjezdPhase::Ready;
	double PhaseT = 0.0;
	FSjezdResult Result;
	/** Consumed by the owner every frame. */
	TArray<ESjezdEvent> Events;

private:
	double Alpha() const;
	void SetPhase(ESjezdPhase P) { Phase = P; PhaseT = 0.0; }
	void Step(const FSjezdInput& In);

	TUniquePtr<FSjezdRun> Current;
	TArray<FSjezdGhost> Ghosts;
	FSjezdPose Prev, Cur;
	double Acc = 0.0;
	int32 RunSteps = 0;
	int32 Beeps = 0;
};
