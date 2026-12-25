#include "View/SjezdTexts.h"

#include "Dom/JsonObject.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

TMap<FString, FString> SjezdTexts::Load(const FString& Language)
{
	TMap<FString, FString> Out;
	FString Json;
	TSharedPtr<FJsonObject> Object;
	const FString File = FPaths::ProjectContentDir() / TEXT("Texts") / Language + TEXT(".json");
	if (!FFileHelper::LoadFileToString(Json, *File) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Object) || !Object)
	{
		UE_LOG(LogTemp, Error, TEXT("texts not readable: %s"), *Language);
		return Out;
	}
	for (const auto& Pair : Object->Values) Out.Add(FString(Pair.Key), Pair.Value->AsString());
	return Out;
}

FText SjezdTexts::Get(const TCHAR* Key)
{
	static const TMap<FString, FString> Texts = Load(
		FInternationalization::Get().GetDefaultCulture()->GetTwoLetterISOLanguageName() == TEXT("en") ? TEXT("en") : TEXT("cs"));
	const FString* Found = Texts.Find(Key);
	return FText::FromString(Found ? *Found : Key);
}
