#pragma once

#include "Commandlets/Commandlet.h"

#include "SjezdLevelsCommandlet.generated.h"

/** Builds every map from nothing (plan ch. 10.4): sjezdue ue levels. */
UCLASS()
class USjezdLevelsCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	virtual int32 Main(const FString& Params) override;
};
