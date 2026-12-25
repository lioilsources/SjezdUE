// Own MCP tools (plan ch. 10.6). Every tool must finish within 60 s.
#pragma once

#include "CoreMinimal.h"
#include "ToolsetRegistry/ToolsetDefinition.h"

#include "SjezdToolset.generated.h"

/** Shortcuts into the Sjezd game: specification, runs, camera and measurements. */
UCLASS(BlueprintType, Hidden)
class USjezdToolset : public UToolsetDefinition
{
	GENERATED_BODY()

public:
	/**
	 * Returns the specification the game was built from.
	 * @return JSON with spec_id and the track lengths in metres.
	 */
	UFUNCTION(meta = (AICallable, AIAccessMode = "Read"), Category = "Sjezd")
	static FString GetSpec();
};
