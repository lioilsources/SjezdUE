// Unattended modes for sjezdue: comparison shots, frame-time benchmark, video frames.
#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Play/SjezdSession.h"
#include "Sound/SjezdDsp.h"

class APlayerController;
class ASjezdScene;

class FSjezdCapture
{
public:
	/** Null when the command line asks for nothing. */
	static TUniquePtr<FSjezdCapture> FromCommandLine();

	/** Called at the start of each frame. */
	void Tick(double Dt, FSjezdSession& Session, double LastCx, APlayerController& Player, ASjezdScene* Scene);
	/** The video gets its sound rendered here, in step with the frames. */
	void Sound(const FSjezdSoundState& State, const TArray<FSjezdTone>& Tones);
	/** The session must stand still for a shot. */
	bool Frozen() const { return Mode == EMode::Shots; }
	bool HideHud() const { return Mode == EMode::Shots; }

private:
	enum class EMode : uint8 { Shots, Bench, Video };
	void TickShots(double Dt, FSjezdSession& Session, ASjezdScene* Scene);
	void SaveSound() const;
	void TickBench(double Dt, FSjezdSession& Session, double LastCx, APlayerController& Player);
	void TickVideo(FSjezdSession& Session);

	EMode Mode = EMode::Shots;
	FString Target;
	int32 Index = -1;
	double Wait = 0.0;
	int32 Frame = 0;
	/** Shots: 0 = the picture, 1 = snow mask, 2 = without shadows; the last two only measure brightness. */
	int32 Pass = 0;
	FSjezdDsp Dsp;
	TArray<int16> Samples;
	TArray<double> Times;
	TArray<FString> Lines;
	TSet<FKey> Held;
};
