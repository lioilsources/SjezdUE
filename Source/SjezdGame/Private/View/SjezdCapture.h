// Unattended modes for sjezdue: comparison shots, frame-time benchmark, video frames.
#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Play/SjezdSession.h"

class APlayerController;

class FSjezdCapture
{
public:
	/** Null when the command line asks for nothing. */
	static TUniquePtr<FSjezdCapture> FromCommandLine();

	/** Called at the start of each frame. */
	void Tick(double Dt, FSjezdSession& Session, double LastCx, APlayerController& Player);
	/** The session must stand still for a shot. */
	bool Frozen() const { return Mode == EMode::Shots; }
	bool HideHud() const { return Mode == EMode::Shots; }

private:
	enum class EMode : uint8 { Shots, Bench, Video };
	void TickShots(double Dt, FSjezdSession& Session);
	void TickBench(double Dt, FSjezdSession& Session, double LastCx, APlayerController& Player);
	void TickVideo(FSjezdSession& Session);

	EMode Mode = EMode::Shots;
	FString Target;
	int32 Index = -1;
	double Wait = 0.0;
	int32 Frame = 0;
	TArray<double> Times;
	TArray<FString> Lines;
	TSet<FKey> Held;
};
