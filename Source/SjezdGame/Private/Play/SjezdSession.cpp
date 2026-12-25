#include "Play/SjezdSession.h"

#include "SjezdSim/Const.h"

FSjezdGhost FSjezdGhost::Simulate(ESjezdDiscipline Discipline)
{
	FSjezdGhost G;
	FSjezdRun Run(Discipline, false);
	G.Trail.Add(Run.Pose());
	while (!Run.Done())
	{
		for (int32 I = 0; I < StepsPerSample; ++I) Run.StepBot();
		G.Trail.Add(Run.Pose());
	}
	G.Final = Run.Live();
	return G;
}

FSjezdPose FSjezdGhost::At(double Steps) const
{
	const double F = FMath::Clamp(Steps / StepsPerSample, 0.0, Trail.Num() - 1.0);
	const int32 I = FMath::Min(FMath::FloorToInt32(F), Trail.Num() - 2);
	return FSjezdPose::Lerp(Trail[I], Trail[I + 1], F - I);
}

FSjezdSession::FSjezdSession()
{
	for (int32 D = 0; D < SJEZD_DISCIPLINES; ++D) Ghosts.Add(FSjezdGhost::Simulate(static_cast<ESjezdDiscipline>(D)));
	Reset(ESjezdDiscipline::Sjezd, false);
}

void FSjezdSession::Reset(ESjezdDiscipline InDiscipline, bool bInAssisted)
{
	Discipline = InDiscipline;
	bAssisted = bInAssisted;
	Current = MakeUnique<FSjezdRun>(Discipline, bAssisted);
	Prev = Cur = Current->Pose();
	Result = {};
	Events.Reset();
	Acc = 0.0;
	RunSteps = 0;
	SetPhase(ESjezdPhase::Ready);
}

void FSjezdSession::Go()
{
	if (Phase != ESjezdPhase::Ready) return;
	SetPhase(ESjezdPhase::Countdown);
	Beeps = 1;
	Events.Add(ESjezdEvent::Beep);
}

double FSjezdSession::Alpha() const { return FMath::Clamp(Acc / sjezd::DT, 0.0, 1.0); }

int32 FSjezdSession::Count() const
{
	return Phase == ESjezdPhase::Countdown ? CountdownBeeps - FMath::FloorToInt32(PhaseT / CountdownGap + 1e-9) : 0;
}

int32 FSjezdSession::Tick(double Dt, TFunctionRef<FSjezdInput()> Sample)
{
	Acc += Dt;
	int32 N = 0;
	for (; Acc >= sjezd::DT && N < MaxStepsPerFrame; ++N)
	{
		Step(Sample());
		Acc -= sjezd::DT;
	}
	// too slow a frame: the game slows down instead of catching up
	Acc = FMath::Min(Acc, sjezd::DT);
	return N;
}

void FSjezdSession::Step(const FSjezdInput& In)
{
	if (Phase == ESjezdPhase::Ready) return;
	PhaseT += sjezd::DT;
	Prev = Cur;
	if (Phase == ESjezdPhase::Countdown)
	{
		const int32 N = FMath::FloorToInt32(PhaseT / CountdownGap + 1e-9);
		if (N >= CountdownBeeps)
		{
			Events.Add(ESjezdEvent::Go);
			SetPhase(ESjezdPhase::Run);
		}
		else if (N >= Beeps)
		{
			++Beeps;
			Events.Add(ESjezdEvent::Beep);
		}
		return;
	}
	++RunSteps;
	if (Phase == ESjezdPhase::Outrun)
	{
		Current->Outrun(sjezd::DT, In.bAction && Discipline == ESjezdDiscipline::Bob);
		Cur = Current->Pose();
	}
	if (Phase != ESjezdPhase::Run) return;
	if (bBot) Current->StepBot();
	else Current->Step(In);
	Cur = Current->Pose();
	if (!Current->Done()) return;
	Result = Current->Result();
	switch (Result.Status)
	{
	case ESjezdStatus::Finish: SetPhase(ESjezdPhase::Outrun); Events.Add(ESjezdEvent::Finish); break;
	case ESjezdStatus::Crash: SetPhase(ESjezdPhase::Crash); Events.Add(ESjezdEvent::Crash); break;
	case ESjezdStatus::Dnf: SetPhase(ESjezdPhase::Dnf); Events.Add(ESjezdEvent::Dnf); break;
	}
}

void FSjezdSession::Seek(double S)
{
	Reset(Discipline, bAssisted);
	SetPhase(ESjezdPhase::Run);
	while (Phase == ESjezdPhase::Run && Cur.S < S)
	{
		Prev = Cur;
		Current->StepBot();
		Cur = Current->Pose();
		++RunSteps;
		if (Current->Done()) break;
	}
	Prev = Cur;
}
