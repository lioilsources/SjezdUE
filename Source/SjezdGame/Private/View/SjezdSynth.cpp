#include "View/SjezdSynth.h"

bool USjezdSynth::Init(int32& SampleRate)
{
	NumChannels = 2;
	Dsp = MakeUnique<FSjezdDsp>(static_cast<float>(SampleRate));
	return true;
}

void USjezdSynth::Update(const FSjezdSoundState& State, const TArray<FSjezdTone>& Tones)
{
	SynthCommand([this, State, Tones]
	{
		if (!Dsp) return;
		Dsp->Set(State);
		for (const FSjezdTone& T : Tones) Dsp->Play(T);
	});
}

int32 USjezdSynth::OnGenerateAudio(float* OutAudio, int32 NumSamples)
{
	Dsp->Render(OutAudio, NumSamples / 2);
	return NumSamples;
}
