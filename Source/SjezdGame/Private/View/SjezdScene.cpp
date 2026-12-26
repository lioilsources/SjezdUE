#include "View/SjezdScene.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

ASjezdScene::ASjezdScene()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Static);
}

UMeshComponent* ASjezdScene::Add(UStaticMesh* Mesh, const TArray<FTransform>& Places, double Cull, bool bShadow, float Glow)
{
	const bool bInstances = Places.Num() > 1 || (Places.Num() == 1 && !Places[0].Equals(FTransform::Identity));
	UStaticMeshComponent* C = bInstances ? NewObject<UInstancedStaticMeshComponent>(this) : NewObject<UStaticMeshComponent>(this);
	C->SetMobility(EComponentMobility::Static);
	C->SetupAttachment(RootComponent);
	C->SetStaticMesh(Mesh);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(bShadow);
	C->bAffectDistanceFieldLighting = bShadow;
	C->SetDefaultCustomPrimitiveDataFloat(GlowSlot, Glow);
	if (auto* Instances = Cast<UInstancedStaticMeshComponent>(C))
	{
		Instances->SetCullDistances(FMath::RoundToInt32(Cull * 85.0), FMath::RoundToInt32(Cull * 100.0));
		Instances->AddInstances(Places, false);
	}
	AddInstanceComponent(C);
	C->RegisterComponent();
	Parts.Add(C);
	return C;
}

void ASjezdScene::ShowSnowMask(bool bOn)
{
	for (UMeshComponent* C : Parts) C->SetCustomPrimitiveDataFloat(MaskSlot, bOn ? 1.0f : 0.0f);
}
