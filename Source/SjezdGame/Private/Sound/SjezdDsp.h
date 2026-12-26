// Ride sound synthesised sample by sample: wind, snow glide, edges, blades on ice, wall touches, tones (spec ch. 12). No engine objects,
// so the tests and the video tool can render it too. Numbers from the web version (src/data/feel.ts).
#pragma once

#include "CoreMinimal.h"
#include "Play/SjezdSession.h"

struct FSjezdSoundState
{
	/** False = everything fades out (menu, pause). */
	bool bOn = false;
	bool bSled = false, bAir = false;
	double V = 0.0, Post = 0.0, ALat = 0.0, Skid = 0.0, Grip = 1.0, G = 1.0;

	static FSjezdSoundState Of(const FSjezdSession& Session, bool bPaused);
};

struct FSjezdTone
{
	float Hz = 0.0f, Seconds = 0.0f, Gain = 0.0f, Delay = 0.0f;
	/** Wall touch: a dying thump with a scrape on top. */
	bool bHit = false;
};

/** Tones for the session events, gates and splits; remembers what it has announced. */
class FSjezdCues
{
public:
	void Collect(const FSjezdSession& Session, TConstArrayView<ESjezdEvent> Events, TArray<FSjezdTone>& Out);

private:
	int32 Gates = 0, Splits = 0, Hits = 0;
};

class FSjezdDsp
{
public:
	explicit FSjezdDsp(float SampleRate = 48000.0f);
	void Set(const FSjezdSoundState& InState) { State = InState; }
	void Play(const FSjezdTone& Tone);
	/** Interleaved stereo, added to nothing: overwrites Out. */
	void Render(float* Out, int32 Frames);

private:
	struct FBiquad
	{
		float B0 = 1, B1 = 0, B2 = 0, A1 = 0, A2 = 0, Z1 = 0, Z2 = 0;
		enum class EKind : uint8 { Low, High, Band };
		void Tune(EKind Kind, float Hz, float Q, float SampleRate);
		float Run(float X)
		{
			const float Y = B0 * X + Z1;
			Z1 = B1 * X - A1 * Y + Z2;
			Z2 = B2 * X - A2 * Y;
			return Y;
		}
	};
	struct FNoise
	{
		uint32 Seed = 1;
		float P0 = 0, P1 = 0, P2 = 0, Last = 0;
		float White();
		float Pink();
		float Brown();
	};
	/** Value that follows its target with a time constant, one update per block. */
	struct FSmooth
	{
		float Now = 0.0f;
		void Follow(float Target, float K) { Now += (Target - Now) * K; }
	};
	struct FVoice
	{
		FSjezdTone Tone;
		float Time = 0.0f;
	};

	const float Rate;
	FSjezdSoundState State;
	FNoise Noise[2];
	FBiquad WindFilter[2], SnowFilter[2], EdgeFilter[2], BladeFilter[2], ScrapeFilter;
	FSmooth Master, Wind, WindHz, Snow, Edge, EdgeHz, Blade, Rattle;
	float RattlePhase = 0.0f;
	float Gust = 0.0f, GustTarget = 0.0f;
	TArray<FVoice> Voices;
};
