#include "Levels/SjezdLevelsCommandlet.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Factories/WorldFactory.h"
#include "GameFramework/PlayerStart.h"
#include "Gen/SjezdGen.h"
#include "Gen/SjezdScenery.h"
#include "Misc/PackageName.h"
#include "Play/SjezdRun.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "View/SjezdScene.h"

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
	UDirectionalLightComponent* AddSun(UWorld* World, float Intensity)
	{
		const FVector ToSun = FRotator(16.0, -40.0, 0.0).Vector();
		ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, (-ToSun).Rotation());
		UDirectionalLightComponent* Light = CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetIntensity(Intensity);
		Light->SetAtmosphereSunLight(true);
		Light->DynamicShadowDistanceMovableLight = 25000.0f;
		Light->DynamicShadowCascades = 4;
		return Light;
	}

	void AddSky(UWorld* World, float Intensity, const FLinearColor& Tint = FLinearColor::White)
	{
		USkyLightComponent* Sky = World->SpawnActor<ASkyLight>()->GetLightComponent();
		Sky->SetMobility(EComponentMobility::Movable);
		Sky->bRealTimeCapture = true;
		Sky->SetIntensity(Intensity);
		Sky->SetLightColor(Tint);
	}

	/** Grey map: no scenery, haze hides that everything below the horizon is black. */
	void LightSeda(UWorld* World)
	{
		AddSun(World, 6.0f);
		World->SpawnActor<ASkyAtmosphere>();
		AddSky(World, 1.5f);
		UExponentialHeightFogComponent* Fog = World->SpawnActor<AExponentialHeightFog>(FVector(0.0, 0.0, -30000.0), FRotator::ZeroRotator)->GetComponent();
		Fog->SetFogDensity(0.012f);
		Fog->SetFogHeightFalloff(0.06f);
		Fog->SetFogInscatteringColor(FLinearColor(0.45f, 0.62f, 0.85f));
		Fog->SetStartDistance(15000.0f);
	}

	void LightCernaStena(UWorld* World)
	{
		UDirectionalLightComponent* Sun = AddSun(World, 8.0f);
		Sun->SetLightColor(FLinearColor(1.0f, 0.95f, 0.88f));
		Sun->LightSourceAngle = 0.6f;
		Sun->CascadeDistributionExponent = 2.2f;
		// beyond the cascades in the tier Wow (r.DistanceFieldShadowing)
		Sun->SetUseRayTracedDistanceFieldShadows(true);
		Sun->DistanceFieldShadowDistance = 90000.0f;
		// the valley floor lies 600 m under the start, the planet must not reach above it
		USkyAtmosphereComponent* Air = World->SpawnActor<ASkyAtmosphere>(FVector(0.0, 0.0, -120000.0), FRotator::ZeroRotator)->GetComponent();
		Air->TransformMode = ESkyAtmosphereTransformMode::PlanetTopAtComponentTransform;
		AddSky(World, 0.95f, FLinearColor(0.72f, 0.88f, 1.0f));
		// thin blue haze, denser in the valley
		UExponentialHeightFogComponent* Fog = World->SpawnActor<AExponentialHeightFog>(FVector(0.0, 0.0, -45000.0), FRotator::ZeroRotator)->GetComponent();
		Fog->SetFogDensity(0.006f);
		Fog->SetFogHeightFalloff(0.03f);
		Fog->SetFogInscatteringColor(FLinearColor(0.35f, 0.50f, 0.75f));
		Fog->SetDirectionalInscatteringColor(FLinearColor(0.9f, 0.7f, 0.45f));
		Fog->SetDirectionalInscatteringExponent(8.0f);
		Fog->SetStartDistance(6000.0f);
		Fog->SetVolumetricFog(true); // only in the tier Wow (r.VolumetricFog)
		Fog->SetVolumetricFogDistance(30000.0f);
		World->SpawnActor<AVolumetricCloud>(); // only in the tier Wow (r.VolumetricCloud)
	}

	UStaticMesh* Baked(const FString& Name)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Generated/CernaStena/SM_%s.SM_%s"), *Name, *Name));
		if (!Mesh) UE_LOG(LogSjezdLevels, Error, TEXT("SM_%s is missing, run sjezdue ue bake"), *Name);
		return Mesh;
	}

	bool PlaceCernaStena(UWorld* World)
	{
		ASjezdScene* Scene = World->SpawnActor<ASjezdScene>();
		const sjezd::Piste& Piste = FSjezdTracks::Get().Piste;
		bool bOk = true;
		auto Add = [&](const FString& Name, const TArray<FTransform>& At, double Cull, bool bShadow, float Glow)
		{
			UStaticMesh* Mesh = Baked(Name);
			if (Mesh) Scene->Add(Mesh, At, Cull, bShadow, Glow);
			bOk &= Mesh != nullptr;
		};
		TMap<ESjezdPart, int32> Numbers;
		for (const FSjezdMesh& M : SjezdGen::BuildPisteSnow(Piste))
		{
			Add(FString::Printf(TEXT("%s_%02d"), M.Part == ESjezdPart::Snow ? TEXT("Trat") : TEXT("Teren"), Numbers.FindOrAdd(M.Part)++), {}, 0.0, true, 0.0f);
		}
		for (const FSjezdProp& P : SjezdGen::BuildPisteScenery(Piste))
		{
			Add(P.Name, P.At, P.Cull, P.bShadow, P.bBright ? 0.4f : 0.0f);
			UE_LOG(LogSjezdLevels, Display, TEXT("%s: %d x %d triangles"), *P.Name, P.At.Num(), P.Mesh.Triangles.Num());
		}
		return bOk;
	}
}

int32 USjezdLevelsCommandlet::Main(const FString&)
{
	UWorld* Seda = NewMap(TEXT("Seda"));
	Seda->SpawnActor<APlayerStart>();
	LightSeda(Seda); // the tracks are built by the game when the map loads
	bool bOk = SaveMap(Seda);

	UWorld* Stena = NewMap(TEXT("CernaStena"));
	Stena->SpawnActor<APlayerStart>();
	LightCernaStena(Stena);
	bOk &= PlaceCernaStena(Stena);
	bOk &= SaveMap(Stena);
	return bOk ? 0 : 1;
}
