#include "View/SjezdTrackActor.h"

#include "Components/DynamicMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "Engine/StaticMesh.h"
#include "Gen/SjezdGen.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Play/SjezdCamera.h"
#include "SjezdSim/Const.h"
#include "EngineUtils.h"
#include "View/SjezdScene.h"

namespace SjezdTrackDetail
{
	struct FLook { FLinearColor Tint; float Band; float Glow = 0.0f; }; // band length along the track [m], 0 = plain tint

	FLook LookOf(ESjezdPart Part)
	{
		switch (Part)
		{
		case ESjezdPart::Snow: return {FLinearColor(0.80f, 0.81f, 0.84f), 10.0f};
		case ESjezdPart::Ice: return {FLinearColor(0.80f, 0.81f, 0.84f), 5.0f};
		case ESjezdPart::Concrete: return {FLinearColor(0.27f, 0.29f, 0.31f), 0.0f};
		case ESjezdPart::Ribs: return {FLinearColor(0.04f, 0.055f, 0.08f), 0.0f};
		case ESjezdPart::GateRed: return {FLinearColor(0.70f, 0.015f, 0.01f), 0.0f, 0.6f};
		case ESjezdPart::GateBlue: return {FLinearColor(0.01f, 0.05f, 0.70f), 0.0f, 0.6f};
		case ESjezdPart::Net: return {FLinearColor(1.0f, 0.17f, 0.005f), 0.0f, 0.6f};
		default: break;
		}
		return {FLinearColor(0.42f, 0.48f, 0.50f), 0.0f};
	}

	UE::Geometry::FDynamicMesh3 Convert(const FSjezdMesh& In)
	{
		UE::Geometry::FDynamicMesh3 M;
		M.EnableAttributes();
		M.Attributes()->EnablePrimaryColors();
		auto* Normals = M.Attributes()->PrimaryNormals();
		auto* UV = M.Attributes()->PrimaryUV();
		auto* Colors = M.Attributes()->PrimaryColors();
		for (const FSjezdVertex& V : In.Vertices)
		{
			// one element per vertex, so all ids stay equal
			M.AppendVertex(V.Pos);
			Normals->AppendElement(FVector3f(V.Normal));
			UV->AppendElement(V.UV);
			Colors->AppendElement(V.Color);
		}
		for (const FIntVector3& T : In.Triangles)
		{
			const UE::Geometry::FIndex3i I(T.X, T.Y, T.Z);
			const int32 Id = M.AppendTriangle(I);
			if (Id < 0) continue;
			Normals->SetTriangle(Id, I);
			UV->SetTriangle(Id, I);
			Colors->SetTriangle(Id, I);
		}
		return M;
	}

	/** Ghost silhouette: length, width, height [m]. */
	const FVector GhostSize[SJEZD_DISCIPLINES] = {{0.35, 0.5, 1.7}, {2.8, 0.8, 0.8}, {1.8, 0.45, 0.3}, {1.8, 0.45, 0.3}};
}

ASjezdTrackActor::ASjezdTrackActor()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Ghost = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ghost"));
	Ghost->SetupAttachment(RootComponent);
	Ghost->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Ghost->SetCastShadow(false);
}

void ASjezdTrackActor::BeginPlay()
{
	Super::BeginPlay();
	const double T0 = FPlatformTime::Seconds();
	const FSjezdTracks& Tracks = FSjezdTracks::Get();
	for (TActorIterator<ASjezdScene> It(GetWorld()); It; ++It) (It->bTrough ? TroughScene : PisteScene) = *It;
	if (!PisteScene) Build(SjezdGen::BuildPiste(Tracks.Piste), FVector4f(-9.0f, Tracks.Piste.s_fin, 0.0f, 0.0f), Piste);
	if (!TroughScene) Build(SjezdGen::BuildTrough(Tracks.Trough), FVector4f(sjezd::ICE_CLOCK, Tracks.Trough.s_fin, 0.0f, 0.0f), Trough);
	Ghost->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	GhostMaterial = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_SedaDuch.M_SedaDuch")), this);
	Ghost->SetMaterial(0, GhostMaterial);
	UE_LOG(LogTemp, Display, TEXT("tracks built in %.0f ms, %d + %d pieces"), (FPlatformTime::Seconds() - T0) * 1e3, Piste.Num(), Trough.Num());
}

void ASjezdTrackActor::Build(const TArray<FSjezdMesh>& Meshes, const FVector4f& Lines, TArray<TObjectPtr<UDynamicMeshComponent>>& Out)
{
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Seda.M_Seda"));
	TMap<ESjezdPart, UMaterialInstanceDynamic*> Materials;
	for (const FSjezdMesh& Mesh : Meshes)
	{
		UMaterialInstanceDynamic*& Material = Materials.FindOrAdd(Mesh.Part);
		if (!Material)
		{
			const SjezdTrackDetail::FLook Look = SjezdTrackDetail::LookOf(Mesh.Part);
			Material = UMaterialInstanceDynamic::Create(Base, this);
			Material->SetVectorParameterValue(TEXT("Tint"), Look.Tint);
			Material->SetScalarParameterValue(TEXT("Band"), Look.Band);
			Material->SetScalarParameterValue(TEXT("Glow"), Look.Glow);
			Material->SetVectorParameterValue(TEXT("Lines"), FLinearColor(Lines.X, Lines.Y, 0.0f, 0.0f));
		}
		UDynamicMeshComponent* C = NewObject<UDynamicMeshComponent>(this);
		C->SetupAttachment(RootComponent);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetMeshDrawPath(EDynamicMeshDrawPath::StaticDraw);
		C->SetTangentsType(EDynamicMeshComponentTangentsMode::NoTangents);
		C->SetMesh(SjezdTrackDetail::Convert(Mesh));
		C->SetMaterial(0, Material);
		C->SetVisibility(false);
		C->RegisterComponent();
		Out.Add(C);
	}
}

void ASjezdTrackActor::Show(ESjezdDiscipline Discipline)
{
	const bool bPiste = Discipline == ESjezdDiscipline::Sjezd;
	for (UDynamicMeshComponent* C : Piste) C->SetVisibility(bPiste);
	bTroughShown = !bPiste;
	if (PisteScene) PisteScene->SetActorHiddenInGame(!bPiste);
	if (TroughScene) TroughScene->SetActorHiddenInGame(bPiste);
	for (UDynamicMeshComponent* C : Trough) C->SetVisibility(!bPiste);
}

void ASjezdTrackActor::PlaceGhost(ESjezdDiscipline Discipline, const FSjezdPose& Pose, const FVector& Eye, bool bVisible)
{
	const FSjezdContact Contact = SjezdCamera::ContactOf(Discipline, Pose);
	const FVector Size = SjezdTrackDetail::GhostSize[static_cast<int32>(Discipline)];
	const FVector Centre = Contact.Pos + Contact.Up * (Size.Z * 50.0);
	const double Fade = FMath::Clamp((FVector::Distance(Centre, Eye) / 100.0 - 2.0) / 6.0, 0.0, 1.0);
	Ghost->SetVisibility(bVisible && Fade > 0.03);
	Ghost->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXZ(Contact.Forward, Contact.Up).ToQuat(), Centre, Size));
	GhostMaterial->SetScalarParameterValue(TEXT("Opacity"), 0.35 * Fade);
}
