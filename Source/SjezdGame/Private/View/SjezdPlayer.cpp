#include "View/SjezdPlayer.h"

#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "SjezdSim/Const.h"
#include "View/SjezdRider.h"
#include "View/SjezdSynth.h"
#include "View/SjezdTiers.h"
#include "View/SjezdTrackActor.h"

ASjezdGameMode::ASjezdGameMode()
{
	DefaultPawnClass = ASjezdPawn::StaticClass();
	PlayerControllerClass = ASjezdPlayerController::StaticClass();
}

ASjezdPawn::ASjezdPawn()
{
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	RootComponent = Camera;
	FPostProcessSettings& P = Camera->PostProcessSettings;
	// fixed exposure: automatic exposure would turn the snow grey
	P.bOverride_AutoExposureMethod = true;
	P.AutoExposureMethod = AEM_Manual;
	P.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	P.AutoExposureApplyPhysicalCameraExposure = false;
	P.bOverride_AutoExposureBias = true;
	P.AutoExposureBias = -0.4f;
	P.bOverride_MotionBlurAmount = true;
	P.MotionBlurAmount = 0.0f; // set every frame, off in the calm camera
	P.bOverride_MotionBlurMax = true;
	P.MotionBlurMax = 3.0f;
	P.bOverride_BloomIntensity = true;
	P.BloomIntensity = 0.35f;
	P.bOverride_VignetteIntensity = true;
	P.VignetteIntensity = 0.25f;
}

void ASjezdPlayerController::BeginPlay()
{
	Super::BeginPlay();
	// -SjezdPhone tries the phone controls on the Mac, the mouse is the finger
	Hud.bPhone = PLATFORM_IOS || PLATFORM_ANDROID || FParse::Param(FCommandLine::Get(), TEXT("SjezdPhone"));
	Hud.Tilt = &Tilt;
	Hud.Touch = &Touch;
	if (Hud.bPhone)
	{
		FString Gyro;
		FConfigCacheIni::LoadGlobalIniFile(Gyro, TEXT("SjezdGyro"));
		GConfig->GetVector(ANSI_TO_TCHAR(FPlatformProperties::IniPlatformName()), TEXT("Signs"), Tilt.Signs, Gyro);
		GConfig->GetVector(ANSI_TO_TCHAR(FPlatformProperties::IniPlatformName()), TEXT("SignsPortrait"), Tilt.SignsPortrait, Gyro);
		Session.Reset(Session.Discipline, true);
		bShowMouseCursor = !(PLATFORM_IOS || PLATFORM_ANDROID);
	}
	FString Tier = PLATFORM_IOS || PLATFORM_ANDROID ? TEXT("Mobil") : TEXT("Plynula");
	FParse::Value(FCommandLine::Get(), TEXT("SjezdTier="), Tier);
	SjezdTiers::Set(Tier);

	Track = GetWorld()->SpawnActor<ASjezdTrackActor>();
	Rider = GetWorld()->SpawnActor<ASjezdRider>();
	Synth = NewObject<USjezdSynth>(this);
	Synth->bAllowSpatialization = false;
	Synth->RegisterComponent();
	Synth->Start();

	Hud.Session = &Session;
	Hud.Input = &Mixer;
	HudWidget = SNew(SSjezdHud, &Hud);
	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport()) Viewport->AddViewportWidgetContent(HudWidget.ToSharedRef());
	Capture = FSjezdCapture::FromCommandLine();
	if (Capture) Hud.bHidden = Capture->HideHud();
	SetInputMode(FInputModeGameOnly());
	Track->Show(Session.Discipline);
	PlaceView(0.0);
}

void ASjezdPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	// the widget reads this object
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (Viewport && HudWidget) Viewport->RemoveViewportWidgetContent(HudWidget.ToSharedRef());
	HudWidget.Reset();
	Super::EndPlay(Reason);
}

bool ASjezdPlayerController::Pressed(std::initializer_list<FKey> Keys) const
{
	for (const FKey& K : Keys)
	{
		if (WasInputKeyJustPressed(K)) return true;
	}
	return false;
}

void ASjezdPlayerController::Restart(ESjezdDiscipline Discipline, bool bAssisted)
{
	Session.Reset(Discipline, bAssisted);
	Mixer.Reset();
	Touch.Release();
	Feel.Reset();
	Cues = {};
	Rider->Clear();
	Hud.bPaused = false;
	Track->Show(Discipline);
}

void ASjezdPlayerController::ReadPhone(double Dt, FSjezdDevices& Out)
{
	FVector Angles, Rate, Acceleration;
	GetInputMotionState(Angles, Rate, Hud.RawGravity, Acceleration);

	int32 Width = 1, Height = 1;
	GetViewportSize(Width, Height);
	Touch.Aspect = static_cast<double>(Width) / FMath::Max(1, Height);
	Tilt.Read(Hud.RawGravity, Dt, Touch.Portrait());
	FSjezdFinger Fingers[FSjezdTouch::Fingers];
	for (int32 I = 0; I < FSjezdTouch::Fingers; ++I)
	{
		double X = 0.0, Y = 0.0;
		GetInputTouchState(static_cast<ETouchIndex::Type>(I), X, Y, Fingers[I].bDown);
		Fingers[I].At = FVector2D(X / FMath::Max(1, Width), Y / FMath::Max(1, Height));
	}
	const bool bTilt = Hud.bTilt && Tilt.Live();
	const ESjezdButton Hit = Touch.Read(Fingers, FSjezdTouch::Buttons(Session.Phase, Session.PhaseT, Hud.bGyroTest, Touch.Portrait()), !bTilt);
	switch (Hit)
	{
	case ESjezdButton::None: break;
	case ESjezdButton::Mode: Restart(Session.Discipline, !Session.bAssisted); break;
	case ESjezdButton::Control: Hud.bTilt = !Hud.bTilt; break;
	case ESjezdButton::Gyro: Hud.bGyroTest = !Hud.bGyroTest; break;
	case ESjezdButton::Menu: Restart(Session.Discipline, Session.bAssisted); break;
	case ESjezdButton::Again: Restart(Session.Discipline, Session.bAssisted);
		[[fallthrough]]; // and straight on
	case ESjezdButton::Start:
		Tilt.Calibrate();
		Session.Go();
		break;
	default: Restart(static_cast<ESjezdDiscipline>(static_cast<int32>(Hit) - static_cast<int32>(ESjezdButton::Sjezd)), Session.bAssisted);
	}
	HoldScreen(Session.Phase == ESjezdPhase::Countdown || Session.Phase == ESjezdPhase::Run);
	Out.Body = bTilt ? Tilt.Com() : Touch.Com;
	Out.bPadAction |= Touch.bAction && Session.Phase == ESjezdPhase::Run;
	// readings for Config/DefaultSjezdGyro.ini, visible in the console of the device
	GyroLog += Dt;
	if (Hud.bGyroTest && GyroLog > 1.0)
	{
		GyroLog = 0.0;
		UE_LOG(LogTemp, Display, TEXT("gyro raw %s screen %s roll %.1f pitch %.1f"), *Hud.RawGravity.ToCompactString(), *Tilt.Screen.ToCompactString(),
			FMath::RadiansToDegrees(Tilt.Roll), FMath::RadiansToDegrees(Tilt.Pitch));
	}
}

void ASjezdPlayerController::HoldScreen(bool bHold)
{
	if (bHold == bHeld) return;
	bHeld = bHold;
#if PLATFORM_IOS || PLATFORM_ANDROID
	// both landscapes together: the platforms do not agree which one is the left one
	FPlatformMisc::SetAllowedDeviceOrientation(!bHold ? EDeviceScreenOrientation::FullSensor : Touch.Portrait() ? EDeviceScreenOrientation::Portrait : EDeviceScreenOrientation::LandscapeSensor);
#endif
}

void ASjezdPlayerController::HandleKeys()
{
	static const FKey Numbers[SJEZD_DISCIPLINES] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four};
	for (int32 D = 0; D < SJEZD_DISCIPLINES; ++D)
	{
		if (Pressed({Numbers[D]})) Restart(static_cast<ESjezdDiscipline>(D), Session.bAssisted);
	}
	if (Pressed({EKeys::M})) Restart(Session.Discipline, !Session.bAssisted);
	if (Pressed({EKeys::R, EKeys::Gamepad_FaceButton_Top})) Restart(Session.Discipline, Session.bAssisted);
	if (Pressed({EKeys::Escape, EKeys::Gamepad_Special_Right})) Hud.bPaused = !Hud.bPaused;
	if (Pressed({EKeys::C})) Hud.bCalm = !Hud.bCalm;
	if (Pressed({EKeys::G})) Hud.bGhost = !Hud.bGhost;
	if (Pressed({EKeys::F1})) Hud.bDebug = !Hud.bDebug;
	if (Pressed({EKeys::T})) SjezdTiers::Set(SjezdTiers::Current() == TEXT("Wow") ? TEXT("Plynula") : TEXT("Wow"));
	if (!Hud.bPaused && Pressed({EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom})) Session.Go();
}

FSjezdDevices ASjezdPlayerController::ReadDevices() const
{
	auto Held = [this](std::initializer_list<FKey> Keys)
	{
		for (const FKey& K : Keys)
		{
			if (IsInputKeyDown(K) || WasInputKeyJustPressed(K)) return true;
		}
		return false;
	};
	FSjezdDevices D;
	D.bLeft = Held({EKeys::Left, EKeys::A});
	D.bRight = Held({EKeys::Right, EKeys::D});
	D.bUp = Held({EKeys::Up, EKeys::W});
	D.bDown = Held({EKeys::Down, EKeys::S});
	D.bAction = Held({EKeys::SpaceBar});
	D.Stick = FVector2D(GetInputAnalogKeyState(EKeys::Gamepad_LeftX), GetInputAnalogKeyState(EKeys::Gamepad_LeftY));
	D.bPadAction = Held({EKeys::Gamepad_FaceButton_Bottom});
	return D;
}

void ASjezdPlayerController::PlaySound()
{
	TArray<FSjezdTone> Tones;
	Cues.Collect(Session, Session.Events, Tones);
	Session.Events.Reset();
	const FSjezdSoundState State = FSjezdSoundState::Of(Session, Hud.bPaused);
	Synth->Update(State, Tones);
	if (Capture) Capture->Sound(State, Tones);
}

void ASjezdPlayerController::PlaceView(double Dt)
{
	const FSjezdPose Pose = Session.Pose();
	const FSjezdLive Live = Session.Run().Live();
	int32 Width = 16, Height = 10;
	GetViewportSize(Width, Height);
	const double Aspect = static_cast<double>(FMath::Max(1, Width)) / FMath::Max(1, Height);
	FSjezdView View = SjezdCamera::ViewOf(Session.Discipline, Pose, Hud.bCalm, Aspect);
	Feel.Apply(Session.Discipline, Pose, Live, Dt, Hud.bCalm, View);
	if (ASjezdPawn* Eye = GetPawn<ASjezdPawn>())
	{
		Eye->SetActorLocationAndRotation(View.Eye, View.Rot);
		Eye->Camera->SetFieldOfView(View.Fov);
		Eye->Camera->PostProcessSettings.MotionBlurAmount = Hud.bCalm ? 0.0f : 0.35f;
		Eye->Camera->PostProcessSettings.VignetteIntensity = 0.25f + 0.9f * View.Flash;
	}
	Rider->Update(Session.Discipline, Pose, Live, View, Aspect, Dt);
	Track->PlaceGhost(Session.Discipline, Session.GhostPose(), View.Eye, Hud.bGhost && Session.GhostVisible());
}

void ASjezdPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	const ESjezdDiscipline Before = Session.Discipline;
	if (Capture) Capture->Tick(DeltaTime, Session, Mixer.Last.Cx, *this, Track->Scene());
	HandleKeys();
	if (Session.Discipline != Before) Track->Show(Session.Discipline);
	FSjezdDevices Devices = ReadDevices();
	if (Hud.bPhone && !Capture) ReadPhone(DeltaTime, Devices);
	Mixer.Read(Devices);
	Hud.FrameMs = FMath::Lerp(Hud.FrameMs, DeltaTime * 1000.0, 0.1);
	Hud.Steps = Hud.bPaused || (Capture && Capture->Frozen()) ? 0 : Session.Tick(DeltaTime, [this] { return Mixer.Sample(sjezd::DT); });
	PlaySound();
	PlaceView(Hud.Steps > 0 ? DeltaTime : 0.0);
}
