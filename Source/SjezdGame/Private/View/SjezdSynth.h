// Plays the ride sound in the engine (plan ch. 12, UR13).
#pragma once

#include "Components/SynthComponent.h"
#include "Sound/SjezdDsp.h"
#include "SjezdSynth.generated.h"

UCLASS()
class USjezdSynth : public USynthComponent
{
	GENERATED_BODY()

public:
	/** Once per frame from the game thread. */
	void Update(const FSjezdSoundState& State, const TArray<FSjezdTone>& Tones);

protected:
	virtual bool Init(int32& SampleRate) override;
	virtual int32 OnGenerateAudio(float* OutAudio, int32 NumSamples) override;

private:
	/** Audio thread only after Init. */
	TUniquePtr<FSjezdDsp> Dsp;
};
