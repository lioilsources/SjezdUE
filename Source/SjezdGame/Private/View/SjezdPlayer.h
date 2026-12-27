// The game in the engine: polls the devices, drives the session, places the camera (plan ch. 9).
#pragma once

#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Play/SjezdCamera.h"
#include "Play/SjezdSession.h"
#include "Sound/SjezdDsp.h"
#include "View/SSjezdHud.h"
#include "View/SjezdCapture.h"
#include "SjezdPlayer.generated.h"

class ASjezdTrackActor;
class UCameraComponent;
class ASjezdRider;
class USjezdSynth;

UCLASS()
class ASjezdGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASjezdGameMode();
};

/** Only a camera. */
UCLASS()
class ASjezdPawn : public APawn
{
	GENERATED_BODY()

public:
	ASjezdPawn();
	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;
};

UCLASS()
class ASjezdPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void PlayerTick(float DeltaTime) override;

private:
	bool Pressed(std::initializer_list<FKey> Keys) const;
	void HandleKeys();
	FSjezdDevices ReadDevices() const;
	/** Phone: buttons, stick and tilt. */
	void ReadPhone(double Dt, FSjezdDevices& Out);
	/** Leaning into a turn must not turn the picture over. */
	void HoldScreen(bool bHold);
	void Restart(ESjezdDiscipline Discipline, bool bAssisted);
	void PlaySound();
	void PlaceView(double Dt);

	FSjezdSession Session;
	FSjezdInputMixer Mixer;
	FSjezdTilt Tilt;
	FSjezdTouch Touch;
	double GyroLog = 0.0;
	bool bHeld = false;
	FSjezdHudModel Hud;
	FSjezdFeel Feel;
	FSjezdCues Cues;
	TSharedPtr<SSjezdHud> HudWidget;
	TUniquePtr<FSjezdCapture> Capture;
	UPROPERTY(Transient)
	TObjectPtr<ASjezdTrackActor> Track;
	UPROPERTY(Transient)
	TObjectPtr<ASjezdRider> Rider;
	UPROPERTY(Transient)
	TObjectPtr<USjezdSynth> Synth;
};
