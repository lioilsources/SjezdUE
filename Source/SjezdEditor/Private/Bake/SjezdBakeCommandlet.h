// Builds the materials and turns the generated geometry into static meshes: sjezdue ue bake (plan ch. 10.3).
#pragma once

#include "Commandlets/Commandlet.h"
#include "SjezdBakeCommandlet.generated.h"

UCLASS()
class USjezdBakeCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	virtual int32 Main(const FString& Params) override;
};
