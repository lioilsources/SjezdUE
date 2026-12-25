#include "Levels/SjezdLevelsCommandlet.h"

#include "Engine/World.h"
#include "Factories/WorldFactory.h"
#include "GameFramework/PlayerStart.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

DEFINE_LOG_CATEGORY_STATIC(LogSjezdLevels, Log, All);

namespace
{
	/** Never loads the previous file, so nothing made by hand can survive. */
	UWorld* NewMap(const TCHAR* Name)
	{
		UPackage* Package = CreatePackage(*(FString(TEXT("/Game/Maps/")) + Name));
		Package->MarkAsFullyLoaded(); // an existing file must not be merged in, and SavePackage refuses a partial package
		UWorldFactory* Factory = NewObject<UWorldFactory>();
		Factory->WorldType = EWorldType::Inactive;
		Factory->bInformEngineOfWorld = false;
		Factory->bCreateWorldPartition = false;
		return CastChecked<UWorld>(Factory->FactoryCreateNew(UWorld::StaticClass(), Package, Name, RF_Public | RF_Standalone, nullptr, GWarn));
	}

	bool SaveMap(UWorld* World)
	{
		UPackage* Package = World->GetPackage();
		const FString File = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetMapPackageExtension());
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		const bool bSaved = UPackage::SavePackage(Package, World, *File, Args);
		UE_LOG(LogSjezdLevels, Display, TEXT("%s %s"), bSaved ? TEXT("saved") : TEXT("FAILED"), *Package->GetName());
		World->DestroyWorld(false);
		return bSaved;
	}
}

int32 USjezdLevelsCommandlet::Main(const FString&)
{
	UWorld* Seda = NewMap(TEXT("Seda"));
	Seda->SpawnActor<APlayerStart>();
	return SaveMap(Seda) ? 0 : 1;
}
