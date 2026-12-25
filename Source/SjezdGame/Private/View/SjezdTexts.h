// UI texts from Content/Texts/{cs,en}.json. System language, Czech by default (plan ch. 9.6).
#pragma once

#include "CoreMinimal.h"

namespace SjezdTexts
{
	FText Get(const TCHAR* Key);
	/** Keys of one language file, for tests. */
	TMap<FString, FString> Load(const FString& Language);
}
