#include "View/SjezdCapture.h"

#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Play/SjezdInputMixer.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "UnrealClient.h"
#include "View/SjezdScene.h"
#include "View/SjezdTiers.h"

namespace SjezdCaptureDetail
{
	struct FPlace
	{
		ESjezdDiscipline Discipline;
		const TCHAR* Track;
		int32 S;
	};
	/** Plan ch. 15. */
	TArray<FPlace> Places()
	{
		TArray<FPlace> P;
		for (int32 S : {5, 100, 176, 300, 430, 590, 980, 1250}) P.Add({ESjezdDiscipline::Sjezd, TEXT("cernastena"), S});
		int32 Sled = static_cast<int32>(ESjezdDiscipline::Bob); // -SjezdSled=2 skeleton, 3 luge
		FParse::Value(FCommandLine::Get(), TEXT("SjezdSled="), Sled);
		for (int32 S : {20, 95, 165, 290, 420, 670, 810, 960}) P.Add({static_cast<ESjezdDiscipline>(FMath::Clamp(Sled, 1, 3)), TEXT("kotlina"), S});
		// -SjezdOnly=<track> for quick looks
		FString Only;
		if (FParse::Value(FCommandLine::Get(), TEXT("SjezdOnly="), Only) && !Only.IsEmpty()) P.RemoveAll([&Only](const FPlace& A) { return Only != A.Track; });
		return P;
	}

	struct FClip
	{
		ESjezdDiscipline Discipline;
		double S, Seconds;
	};
	const FClip Clips[] = {{ESjezdDiscipline::Sjezd, 20, 24}, {ESjezdDiscipline::Sjezd, 860, 16}, {ESjezdDiscipline::Bob, 250, 8}, {ESjezdDiscipline::Skeleton, 560, 6}, {ESjezdDiscipline::Sane, 700, 6}};
	constexpr double VideoFps = 30.0;

	const TCHAR* const Names[SJEZD_DISCIPLINES] = {TEXT("sjezd"), TEXT("bob"), TEXT("skeleton"), TEXT("sane")};
}

using namespace SjezdCaptureDetail;

TUniquePtr<FSjezdCapture> FSjezdCapture::FromCommandLine()
{
	TUniquePtr<FSjezdCapture> C = MakeUnique<FSjezdCapture>();
	if (FParse::Value(FCommandLine::Get(), TEXT("SjezdShots="), C->Target)) C->Mode = EMode::Shots;
	else if (FParse::Value(FCommandLine::Get(), TEXT("SjezdBench="), C->Target)) C->Mode = EMode::Bench;
	else if (FParse::Value(FCommandLine::Get(), TEXT("SjezdVideo="), C->Target)) C->Mode = EMode::Video;
	else return nullptr;
	if (C->Mode == EMode::Bench)
	{
		for (const TCHAR* Var : {TEXT("r.VSync"), TEXT("t.MaxFPS")}) IConsoleManager::Get().FindConsoleVariable(Var)->Set(0, ECVF_SetByCode);
	}
	return C;
}

void FSjezdCapture::Tick(double Dt, FSjezdSession& Session, double LastCx, APlayerController& Player, ASjezdScene* Scene)
{
	switch (Mode)
	{
	case EMode::Shots: TickShots(Dt, Session, Scene); break;
	case EMode::Bench: TickBench(Dt, Session, LastCx, Player); break;
	case EMode::Video: TickVideo(Session); break;
	}
}

void FSjezdCapture::TickShots(double Dt, FSjezdSession& Session, ASjezdScene* Scene)
{
	const TArray<FPlace> All = Places();
	Wait -= Dt;
	if (++Frame < 40 || Wait > 0.0) return;
	const bool bMeasure = Index >= 0 && Scene && All[Index].Discipline == ESjezdDiscipline::Sjezd;
	auto SetPass = [&](int32 P)
	{
		Pass = P;
		if (Scene) Scene->ShowSnowMask(P == 1);
		IConsoleManager::Get().FindConsoleVariable(TEXT("ShowFlag.DynamicShadows"))->Set(P == 2 ? 0 : 2, ECVF_SetByConsole);
		IConsoleManager::Get().FindConsoleVariable(TEXT("ShowFlag.Bloom"))->Set(P == 1 ? 0 : 2, ECVF_SetByConsole);
		Frame = 0;
		Wait = 0.6;
	};
	if (Index >= 0 && Frame < 100000)
	{
		static const TCHAR* const Suffix[] = {TEXT(""), TEXT(".mask"), TEXT(".noshadow")};
		// the measuring passes go next to the target, not into the repo
		const FString Dir = Pass == 0 ? Target : FPaths::ProjectDir() / TEXT("run/shots-measure") / SjezdTiers::Current();
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s/%s_%d%s.png"), *Dir, All[Index].Track, All[Index].S, Suffix[Pass]), false, false);
		Frame = 100000; // the request is served at the end of this frame, move on in the next one
		return;
	}
	if (bMeasure && Pass < 2)
	{
		SetPass(Pass + 1);
		return;
	}
	SetPass(0);
	if (++Index == All.Num())
	{
		FPlatformMisc::RequestExit(false);
		return;
	}
	Session.Reset(All[Index].Discipline, false);
	Session.Seek(All[Index].S);
	Wait = Index == 0 ? 12.0 : 1.5; // shaders and temporal upscaling settle
}

void FSjezdCapture::Sound(const FSjezdSoundState& State, const TArray<FSjezdTone>& Tones)
{
	if (Mode != EMode::Video || Index < 0) return;
	Dsp.Set(State);
	for (const FSjezdTone& T : Tones) Dsp.Play(T);
	constexpr int32 PerFrame = static_cast<int32>(48000.0 / VideoFps);
	float Block[2 * PerFrame];
	Dsp.Render(Block, PerFrame);
	for (float X : Block) Samples.Add(static_cast<int16>(FMath::Clamp(X, -1.0f, 1.0f) * 32767.0f));
}

/** Raw 16-bit stereo at 48 kHz, sjezdue joins it with the frames. */
void FSjezdCapture::SaveSound() const
{
	FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16)), *(Target / TEXT("sound.pcm")));
}

void FSjezdCapture::TickBench(double Dt, FSjezdSession& Session, double LastCx, APlayerController& Player)
{
	auto Key = [&](FKey K, bool bDown)
	{
		if (bDown == Held.Contains(K)) return;
		if (bDown) Held.Add(K);
		else Held.Remove(K);
		Player.InputKey(FInputKeyEventArgs::CreateSimulated(K, bDown ? IE_Pressed : IE_Released, bDown ? 1.0f : 0.0f));
	};
	auto Release = [&] { for (const FKey& K : TArray<FKey>(Held.Array())) Key(K, false); };
	static const FKey Numbers[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four};

	// both modes, all disciplines, driven only by key presses
	Wait += Dt;
	const bool bOver = Index >= 0 && Session.Phase != ESjezdPhase::Ready && Session.Phase != ESjezdPhase::Countdown && Session.Phase != ESjezdPhase::Run;
	// the number key takes effect one frame later, until then the old run is still over
	if (bOver && Times.IsEmpty()) return;
	if (Index < 0 ? Wait > 5.0 : bOver)
	{
		if (Index >= 0)
		{
			Times.Sort();
			double Sum = 0.0;
			for (double T : Times) Sum += T;
			const double Mean = Sum / Times.Num(), P95 = Times[Times.Num() * 95 / 100], Worst = Times.Last();
			Lines.Add(FString::Printf(TEXT("{\"run\":\"%s_%s\",\"status\":%d,\"time\":%.3f,\"s\":%.1f,\"fps\":%.1f,\"ms\":%.2f,\"ms_p95\":%.2f,\"ms_max\":%.2f}"),
				Names[static_cast<int32>(Session.Discipline)], Session.bAssisted ? TEXT("asist") : TEXT("manual"), static_cast<int32>(Session.Result.Status),
				Session.Result.Time, Session.Result.S, 1000.0 / Mean, Mean, P95, Worst));
			UE_LOG(LogTemp, Display, TEXT("bench %s"), *Lines.Last());
		}
		Release();
		Times.Reset();
		// -SjezdOnly=cernastena or kotlina rides one track
		static const FString Only = [] { FString O; FParse::Value(FCommandLine::Get(), TEXT("SjezdOnly="), O); return O; }();
		do ++Index;
		while (Index < 2 * SJEZD_DISCIPLINES && !Only.IsEmpty() && (Index % SJEZD_DISCIPLINES == 0) != (Only == TEXT("cernastena")));
		if (Index == 2 * SJEZD_DISCIPLINES)
		{
			FFileHelper::SaveStringToFile(TEXT("[\n") + FString::Join(Lines, TEXT(",\n")) + TEXT("\n]\n"), *Target);
			FPlatformMisc::RequestExit(false);
			return;
		}
		Key(Numbers[Index % SJEZD_DISCIPLINES], true);
		Frame = 0;
		return;
	}
	if (Index < 0) return;
	if (Session.Phase == ESjezdPhase::Ready)
	{
		// one key per frame: release the number, switch the mode for the second half, start
		if (++Frame == 2) Release();
		if (Frame == 4 && Session.bAssisted != (Index >= SJEZD_DISCIPLINES)) Key(EKeys::M, true);
		if (Frame == 6) Release();
		if (Frame == 30) Key(EKeys::SpaceBar, true);
		return;
	}
	if (Session.Phase == ESjezdPhase::Countdown)
	{
		Release();
		return;
	}
	Times.Add(Dt * 1000.0);
	const FSjezdDevices Keys = SjezdKeysTowards(Session.Advice(), LastCx);
	Key(EKeys::Right, Keys.bRight);
	Key(EKeys::Left, Keys.bLeft);
	Key(EKeys::Up, Keys.bUp);
	Key(EKeys::Down, Keys.bDown);
	Key(EKeys::SpaceBar, Keys.bAction);
}

void FSjezdCapture::TickVideo(FSjezdSession& Session)
{
	if (Index < 0)
	{
		// real time for the shaders to settle, then a fixed step so that every frame is saved
		if (Frame++ == 0) Wait = FPlatformTime::Seconds();
		if (FPlatformTime::Seconds() - Wait < 8.0) return;
		FApp::SetUseFixedTimeStep(true);
		FApp::SetFixedDeltaTime(1.0 / VideoFps);
		Wait = 0.0;
		Frame = 0;
	}
	if (Index < 0 || Wait <= 0.0)
	{
		// -SjezdOnly=kotlina keeps the trough, cernastena the last clip of the piste: forest, jump, finish, braking
		static const FString Only = [] { FString O; FParse::Value(FCommandLine::Get(), TEXT("SjezdOnly="), O); return O; }();
		auto Skip = [](const FClip& C) { return !Only.IsEmpty() && (C.Discipline == ESjezdDiscipline::Sjezd ? Only != TEXT("cernastena") || C.S < 800 : Only != TEXT("kotlina")); };
		do ++Index;
		while (Index < UE_ARRAY_COUNT(Clips) && Skip(Clips[Index]));
		if (Index == UE_ARRAY_COUNT(Clips))
		{
			SaveSound();
			FPlatformMisc::RequestExit(false);
			return;
		}
		Session.bBot = true;
		Session.Reset(Clips[Index].Discipline, false);
		Session.Seek(Clips[Index].S);
		Wait = Clips[Index].Seconds;
	}
	Wait -= 1.0 / VideoFps;
	FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s/%05d.png"), *Target, Frame++), true, false);
}
