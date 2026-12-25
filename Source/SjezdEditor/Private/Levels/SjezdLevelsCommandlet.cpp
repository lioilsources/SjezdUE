#include "Levels/SjezdLevelsCommandlet.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "Factories/WorldFactory.h"
#include "GameFramework/PlayerStart.h"
#include "Materials/SjezdMaterials.h"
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

	/** Low winter sun, 16 degrees above the horizon and 40 degrees left of the first slope (plan ch. 11.2). */
	void AddLight(UWorld* World)
	{
		const FVector ToSun = FRotator(16.0, -40.0, 0.0).Vector();
		ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, (-ToSun).Rotation());
		UDirectionalLightComponent* Light = CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetIntensity(6.0f);
		Light->SetAtmosphereSunLight(true);
		Light->DynamicShadowDistanceMovableLight = 25000.0f;
		Light->DynamicShadowCascades = 4;

		World->SpawnActor<ASkyAtmosphere>();
		USkyLightComponent* Sky = World->SpawnActor<ASkyLight>()->GetLightComponent();
		Sky->SetMobility(EComponentMobility::Movable);
		Sky->bRealTimeCapture = true;
		Sky->SetIntensity(1.5f);

		// haze over the valley; without it everything below the horizon is black
		UExponentialHeightFogComponent* Fog = World->SpawnActor<AExponentialHeightFog>(FVector(0.0, 0.0, -30000.0), FRotator::ZeroRotator)->GetComponent();
		Fog->SetFogDensity(0.012f);
		Fog->SetFogHeightFalloff(0.06f);
		Fog->SetFogInscatteringColor(FLinearColor(0.45f, 0.62f, 0.85f));
		Fog->SetStartDistance(15000.0f);
	}
}

int32 USjezdLevelsCommandlet::Main(const FString&)
{
	UWorld* Seda = NewMap(TEXT("Seda"));
	Seda->SpawnActor<APlayerStart>();
	AddLight(Seda); // the tracks are built by the game when the map loads
	const bool bMap = SaveMap(Seda);
	return SjezdMaterials::BuildAll() && bMap ? 0 : 1;
}
