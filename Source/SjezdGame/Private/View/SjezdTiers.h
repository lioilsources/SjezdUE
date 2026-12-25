// Quality tiers: lists of console variables in Config/DefaultSjezdTiers.ini (plan ch. 11.1).
#pragma once

#include "CoreMinimal.h"

namespace SjezdTiers
{
	/** False when the tier does not exist. */
	bool Set(const FString& Name);
	const FString& Current();
}
