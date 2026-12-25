#include "View/SjezdBeep.h"

bool USjezdBeep::Init(int32& SampleRate)
{
	NumChannels = 1;
	Rate = SampleRate;
	return true;
}

void USjezdBeep::Play(float InFrequency, float Seconds)
{
	SynthCommand([this, InFrequency, Seconds]
	{
		Frequency = InFrequency;
		Left = static_cast<int32>(Seconds * Rate);
	});
}

int32 USjezdBeep::OnGenerateAudio(float* OutAudio, int32 NumSamples)
{
	for (int32 I = 0; I < NumSamples; ++I)
	{
		// 5 ms ramps, no clicks
		const float Target = Left > 0 ? 0.25f : 0.0f;
		const float Ramp = 0.25f / (0.005f * Rate);
		Level += FMath::Clamp(Target - Level, -Ramp, Ramp);
		Left = FMath::Max(0, Left - 1);
		Phase = FMath::Fmod(Phase + Frequency / Rate, 1.0f);
		OutAudio[I] = Level * FMath::Sin(UE_TWO_PI * Phase);
	}
	return NumSamples;
}
