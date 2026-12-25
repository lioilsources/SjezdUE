#include "View/SjezdTiers.h"

#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"

namespace SjezdTiersDetail
{
	FString Name;

	const FString& IniFile()
	{
		static const FString File = []
		{
			FString F;
			FConfigCacheIni::LoadGlobalIniFile(F, TEXT("SjezdTiers"));
			return F;
		}();
		return File;
	}

	FAutoConsoleCommand Command(TEXT("sjezd.Tier"), TEXT("Quality tier: Wow, Plynula"),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args) { SjezdTiers::Set(Args.IsEmpty() ? FString() : Args[0]); }));
}

const FString& SjezdTiers::Current() { return SjezdTiersDetail::Name; }

bool SjezdTiers::Set(const FString& Name)
{
	TArray<FString> Lines;
	GConfig->GetArray(*Name, TEXT("CVar"), Lines, SjezdTiersDetail::IniFile());
	if (Lines.IsEmpty())
	{
		UE_LOG(LogTemp, Error, TEXT("unknown quality tier '%s'"), *Name);
		return false;
	}
	for (const FString& Line : Lines)
	{
		FString Key, Value;
		Line.Split(TEXT("="), &Key, &Value);
		IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(*Key);
		if (Var) Var->Set(*Value, ECVF_SetByCode);
		else UE_LOG(LogTemp, Error, TEXT("tier %s: no console variable %s"), *Name, *Key);
	}
	SjezdTiersDetail::Name = Name;
	UE_LOG(LogTemp, Display, TEXT("quality tier %s"), *Name);
	return true;
}
