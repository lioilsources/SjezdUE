#include "Sound/SjezdDsp.h"

namespace SjezdDspConst
{
	constexpr float Master = 1.1f, VRef = 40.0f, Tau = 0.05f;
	constexpr float WindGain = 0.42f, WindHz0 = 300.0f, WindHzPerV = 28.0f, WindQ = 0.9f, AeroDb = -4.0f, AirBoost = 1.6f;
	constexpr float SnowGain = 0.55f, SnowHz = 500.0f;
	constexpr float EdgeGain = 0.16f, EdgeHzLow = 2000.0f, EdgeHzHigh = 6000.0f, ALatRef = 15.0f, SkidMul = 2.0f;
	constexpr float BladeGain = 0.6f, BladeHz0 = 120.0f, BladeHzPerV = 6.0f, RattleHz = 32.0f, RattlePerG = 0.25f;
	constexpr float HitGain = 0.5f, HitPerV = 0.35f, ThumpHz = 60.0f, ScrapeHz = 1800.0f;
	constexpr int32 Block = 32;
}

FSjezdSoundState FSjezdSoundState::Of(const FSjezdSession& Session, bool bPaused)
{
	const FSjezdPose Pose = Session.Pose();
	const FSjezdLive Live = Session.Run().Live();
	FSjezdSoundState S;
	S.bOn = !bPaused && (Session.Phase == ESjezdPhase::Run || Session.Phase == ESjezdPhase::Outrun);
	S.bSled = Session.Discipline != ESjezdDiscipline::Sjezd;
	S.bAir = Pose.bAir;
	S.V = Pose.V;
	S.Post = Pose.Post;
	S.ALat = Live.ALat;
	S.Skid = FMath::Max(Live.Skid, Live.Brake);
	S.Grip = Live.Grip;
	S.G = Live.G;
	return S;
}

void FSjezdCues::Collect(const FSjezdSession& Session, TConstArrayView<ESjezdEvent> Events, TArray<FSjezdTone>& Out)
{
	for (ESjezdEvent E : Events)
	{
		switch (E)
		{
		case ESjezdEvent::Beep: Out.Add({800.0f, 0.12f, 0.18f}); break;
		case ESjezdEvent::Go: Out.Add({1200.0f, 0.45f, 0.18f}); break;
		case ESjezdEvent::Finish: Out.Append({{1047.0f, 0.14f, 0.16f}, {1319.0f, 0.14f, 0.16f, 0.13f}, {1568.0f, 0.5f, 0.16f, 0.26f}}); break;
		default: break;
		}
	}
	const FSjezdLive Live = Session.Run().Live();
	if (Live.GatesPassed > Gates) Out.Add({1500.0f, 0.05f, 0.08f});
	Gates = Live.GatesPassed;
	if (Live.Splits.Num() > Splits)
	{
		const int32 I = Live.Splits.Num() - 1;
		const auto& Coach = Session.Ghost().Final.Splits;
		const bool bGreen = I < Coach.Num() && Live.Splits[I] <= Coach[I];
		Out.Add({bGreen ? 1760.0f : 520.0f, 0.18f, 0.14f});
	}
	Splits = Live.Splits.Num();
	if (Live.Hits > Hits)
	{
		using namespace SjezdDspConst;
		Out.Add({ThumpHz, 0.18f, HitGain * FMath::Min(1.0f, HitPerV * static_cast<float>(FMath::Abs(Live.HitV))), 0.0f, true});
	}
	Hits = Live.Hits;
}

void FSjezdDsp::FBiquad::Tune(EKind Kind, float Hz, float Q, float SampleRate)
{
	const float W = UE_TWO_PI * FMath::Clamp(Hz, 20.0f, SampleRate * 0.45f) / SampleRate, C = FMath::Cos(W), Alpha = FMath::Sin(W) / (2.0f * Q), A0 = 1.0f + Alpha;
	switch (Kind)
	{
	case EKind::Low: B0 = B2 = (1.0f - C) * 0.5f; B1 = 1.0f - C; break;
	case EKind::High: B0 = B2 = (1.0f + C) * 0.5f; B1 = -1.0f - C; break;
	case EKind::Band: B0 = Alpha; B1 = 0.0f; B2 = -Alpha; break;
	}
	B0 /= A0;
	B1 /= A0;
	B2 /= A0;
	A1 = -2.0f * C / A0;
	A2 = (1.0f - Alpha) / A0;
}

float FSjezdDsp::FNoise::White()
{
	Seed = Seed * 1664525u + 1013904223u;
	return static_cast<float>(Seed) / 2147483648.0f - 1.0f;
}

float FSjezdDsp::FNoise::Pink()
{
	const float W = White();
	P0 = 0.99765f * P0 + W * 0.099046f;
	P1 = 0.963f * P1 + W * 0.2965164f;
	P2 = 0.57f * P2 + W * 1.0526913f;
	return (P0 + P1 + P2 + W * 0.1848f) * 0.11f;
}

float FSjezdDsp::FNoise::Brown()
{
	Last = (Last + 0.02f * White()) / 1.02f;
	return Last * 3.5f;
}

FSjezdDsp::FSjezdDsp(float SampleRate) : Rate(SampleRate)
{
	Noise[0].Seed = 11;
	Noise[1].Seed = 7919;
	WindHz.Now = SjezdDspConst::WindHz0;
	EdgeHz.Now = SjezdDspConst::EdgeHzLow;
	for (FBiquad& F : SnowFilter) F.Tune(FBiquad::EKind::Low, SjezdDspConst::SnowHz, 0.7f, Rate);
	ScrapeFilter.Tune(FBiquad::EKind::Band, SjezdDspConst::ScrapeHz, 0.8f, Rate);
}

void FSjezdDsp::Play(const FSjezdTone& Tone)
{
	Voices.Add({Tone, -Tone.Delay});
}

void FSjezdDsp::Render(float* Out, int32 Frames)
{
	using namespace SjezdDspConst;
	const float K = 1.0f - FMath::Exp(-Block / (Tau * Rate));
	const float Vr = State.V / VRef;
	const float Aero = FMath::Pow(10.0f, AeroDb * FMath::Clamp<float>(State.Post, 0.0f, 1.0f) / 20.0f);
	const float WindTo = WindGain * FMath::Min(2.0f, Vr * Vr) * Aero * (State.bAir ? AirBoost : 1.0f);
	const bool bSnow = !State.bSled && !State.bAir;
	const float SnowTo = bSnow ? SnowGain * FMath::Min(1.5f, Vr) : 0.0f;
	const float Cut = FMath::Max(FMath::Abs(State.ALat) / ALatRef * (State.Skid > 0.0 ? SkidMul : 1.0f), State.Skid * Vr * SkidMul);
	const float EdgeTo = bSnow ? EdgeGain * FMath::Min(2.5f, Cut) : 0.0f;
	const float BladeTo = State.bSled ? BladeGain * FMath::Min(1.5f, Vr) : 0.0f;
	const float RattleTo = State.bSled ? FMath::Clamp<float>((State.G - 1.0) * RattlePerG, 0.0f, 0.9f) : 0.0f;
	for (int32 First = 0; First < Frames; First += Block)
	{
		Master.Follow(State.bOn ? SjezdDspConst::Master : 0.0f, K);
		if (Noise[0].White() > 0.996f) GustTarget = Noise[0].White();
		Gust += (GustTarget - Gust) * K * 0.12f;
		Wind.Follow(WindTo * (1.0f + 0.22f * Gust), K);
		WindHz.Follow((WindHz0 + WindHzPerV * State.V) * (1.0f + 0.10f * Gust), K);
		Snow.Follow(SnowTo, K);
		Edge.Follow(EdgeTo, K);
		EdgeHz.Follow(State.Grip < 1.0 ? EdgeHzHigh : EdgeHzLow, K);
		Blade.Follow(BladeTo, K);
		Rattle.Follow(RattleTo, K);
		for (int32 C = 0; C < 2; ++C)
		{
			BladeFilter[C].Tune(FBiquad::EKind::Low, BladeHz0 + BladeHzPerV * State.V, 0.9f, Rate);
			WindFilter[C].Tune(FBiquad::EKind::Band, WindHz.Now, WindQ, Rate);
			EdgeFilter[C].Tune(FBiquad::EKind::High, EdgeHz.Now, 0.7f, Rate);
		}
		for (int32 I = First; I < FMath::Min(First + Block, Frames); ++I)
		{
			float Tones = 0.0f, Scrape = 0.0f;
			RattlePhase = FMath::Frac(RattlePhase + RattleHz / Rate);
			const float Blades = Blade.Now * (1.0f + Rattle.Now * FMath::Sin(UE_TWO_PI * RattlePhase));
			for (FVoice& V : Voices)
			{
				V.Time += 1.0f / Rate;
				if (V.Tone.bHit)
				{
					// thump fades to 0.1 % in 0.18 s, the scrape in 0.12 s
					Tones += 1.4f * V.Tone.Gain * FMath::Exp(-38.0f * V.Time) * FMath::Sin(UE_TWO_PI * V.Tone.Hz * V.Time);
					Scrape += V.Tone.Gain * FMath::Exp(-56.0f * V.Time);
					continue;
				}
				const float Ramp = FMath::Clamp(FMath::Min(V.Time, V.Tone.Seconds - V.Time) / 0.01f, 0.0f, 1.0f); // no clicks
				Tones += V.Tone.Gain * Ramp * FMath::Sin(UE_TWO_PI * V.Tone.Hz * FMath::Max(0.0f, V.Time));
			}
			if (Scrape > 0.0f) Tones += ScrapeFilter.Run(Noise[0].White()) * Scrape;
			for (int32 C = 0; C < 2; ++C)
			{
				FNoise& N = Noise[C];
				const float Brown = N.Brown();
				const float Ride = WindFilter[C].Run(N.Pink()) * Wind.Now * 3.0f + SnowFilter[C].Run(Brown) * Snow.Now + BladeFilter[C].Run(Brown) * Blades + EdgeFilter[C].Run(N.White() * 0.5f) * Edge.Now;
				const float X = Ride * Master.Now + Tones;
				Out[2 * I + C] = X / (1.0f + FMath::Abs(X) * 0.25f); // soft limit
			}
		}
	}
	Voices.RemoveAll([](const FVoice& V) { return V.Time > V.Tone.Seconds; });
}
