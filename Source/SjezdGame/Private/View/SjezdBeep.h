// Start signal: three beeps and a longer, higher tone, synthesised (plan UR13).
#pragma once

#include "Components/SynthComponent.h"
#include "SjezdBeep.generated.h"

UCLASS()
class USjezdBeep : public USynthComponent
{
	GENERATED_BODY()

public:
	void Play(float InFrequency, float Seconds);

protected:
	virtual bool Init(int32& SampleRate) override;
	virtual int32 OnGenerateAudio(float* OutAudio, int32 NumSamples) override;

private:
	// audio thread only
	float Rate = 48000.0f, Frequency = 0.0f, Phase = 0.0f, Level = 0.0f;
	int32 Left = 0;
};
