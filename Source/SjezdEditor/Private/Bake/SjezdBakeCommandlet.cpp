#include "Bake/SjezdBakeCommandlet.h"

#include "Engine/StaticMesh.h"
#include "Gen/SjezdGen.h"
#include "Gen/SjezdScenery.h"
#include "Materials/Material.h"
#include "Materials/SjezdMaterials.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Play/SjezdRun.h"
#include "SjezdSim/Spec.gen.h"
#include "StaticMeshAttributes.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

DEFINE_LOG_CATEGORY_STATIC(LogSjezdBake, Log, All);

namespace SjezdBakeDetail
{
	const TCHAR* MaterialOf(ESjezdPart Part)
	{
		switch (Part)
		{
		case ESjezdPart::Snow:
		case ESjezdPart::Ground: return TEXT("M_Snih");
		case ESjezdPart::Mountains: return TEXT("M_Hory");
		case ESjezdPart::NetCloth: return TEXT("M_Sit");
		default: return TEXT("M_Kulisy");
		}
	}

	FMeshDescription Describe(const FSjezdMesh& In)
	{
		FMeshDescription M;
		FStaticMeshAttributes A(M);
		A.Register();
		TVertexAttributesRef<FVector3f> Positions = A.GetVertexPositions();
		TVertexInstanceAttributesRef<FVector3f> Normals = A.GetVertexInstanceNormals(), Tangents = A.GetVertexInstanceTangents();
		TVertexInstanceAttributesRef<float> Signs = A.GetVertexInstanceBinormalSigns();
		TVertexInstanceAttributesRef<FVector4f> Colors = A.GetVertexInstanceColors();
		TVertexInstanceAttributesRef<FVector2f> UVs = A.GetVertexInstanceUVs();
		UVs.SetNumChannels(2);
		const FPolygonGroupID Group = M.CreatePolygonGroup();
		A.GetPolygonGroupMaterialSlotNames()[Group] = TEXT("Material");
		TArray<FVertexInstanceID> Ids;
		for (const FSjezdVertex& V : In.Vertices)
		{
			const FVertexID Vertex = M.CreateVertex();
			Positions[Vertex] = FVector3f(V.Pos);
			const FVertexInstanceID I = M.CreateVertexInstance(Vertex);
			Normals[I] = FVector3f(V.Normal);
			Tangents[I] = FVector3f(V.Tangent);
			Signs[I] = -1.0f; // UV.Y grows along cross(tangent, normal)
			// the mesh builder encodes colours as sRGB, the shader reads the bytes as they are
			auto Byte = [](float F) { return static_cast<uint8>(FMath::RoundToInt32(FMath::Clamp(F, 0.0f, 1.0f) * 255.0f)); };
			const FLinearColor Linear = FLinearColor::FromSRGBColor(FColor(Byte(V.Color.X), Byte(V.Color.Y), Byte(V.Color.Z)));
			Colors[I] = FVector4f(Linear.R, Linear.G, Linear.B, V.Color.W);
			UVs.Set(I, 0, V.UV);
			UVs.Set(I, 1, V.UV1);
			Ids.Add(I);
		}
		for (const FIntVector3& T : In.Triangles)
		{
			const FVector &P0 = In.Vertices[T.X].Pos, &P1 = In.Vertices[T.Y].Pos, &P2 = In.Vertices[T.Z].Pos;
			if (FVector::CrossProduct(P1 - P0, P2 - P0).SizeSquared() < 1e-4) continue;
			M.CreateTriangle(Group, {Ids[T.X], Ids[T.Y], Ids[T.Z]});
		}
		return M;
	}

	bool Bake(const FString& Folder, const FString& Name, const FSjezdMesh& In)
	{
		const FString Path = TEXT("/Game/Generated/") + Folder + TEXT("/SM_") + Name;
		UPackage* Package = CreatePackage(*Path);
		Package->MarkAsFullyLoaded(); // an existing file must not be merged in
		UStaticMesh* Mesh = NewObject<UStaticMesh>(Package, *(TEXT("SM_") + Name), RF_Public | RF_Standalone);
		const FString Material = MaterialOf(In.Part);
		Mesh->GetStaticMaterials().Add(FStaticMaterial(LoadObject<UMaterialInterface>(nullptr, *(TEXT("/Game/Materials/") + Material + TEXT(".") + Material)), TEXT("Material"), TEXT("Material")));
		Mesh->SetNumSourceModels(1);
		FMeshBuildSettings& Settings = Mesh->GetSourceModel(0).BuildSettings;
		Settings.bRecomputeNormals = false;
		Settings.bRecomputeTangents = false;
		Settings.bGenerateLightmapUVs = false;
		Settings.bUseFullPrecisionUVs = true; // metres along the track
		Settings.bUseHighPrecisionTangentBasis = true;
		Settings.bGenerateDistanceFieldAsIfTwoSided = true;
		Mesh->CreateMeshDescription(0, Describe(In));
		Mesh->CommitMeshDescription(0);
		TArray<FText> Errors;
		Mesh->Build(true, &Errors);
		for (const FText& E : Errors) UE_LOG(LogSjezdBake, Error, TEXT("%s: %s"), *Name, *E.ToString());
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		return UPackage::SavePackage(Package, Mesh, *FPackageName::LongPackageNameToFilename(Path, FPackageName::GetAssetPackageExtension()), Args) && Errors.IsEmpty();
	}
}

int32 USjezdBakeCommandlet::Main(const FString&)
{
	using namespace SjezdBakeDetail;
	bool bOk = SjezdMaterials::BuildAll();
	const sjezd::Piste& Piste = FSjezdTracks::Get().Piste;
	int32 Count = 0;
	TMap<ESjezdPart, int32> Numbers;
	for (const FSjezdMesh& M : SjezdGen::BuildPisteSnow(Piste))
	{
		const TCHAR* Kind = M.Part == ESjezdPart::Snow ? TEXT("Trat") : TEXT("Teren");
		bOk &= Bake(TEXT("CernaStena"), FString::Printf(TEXT("%s_%02d"), Kind, Numbers.FindOrAdd(M.Part)++), M);
		++Count;
	}
	for (const FSjezdProp& P : SjezdGen::BuildPisteScenery(Piste))
	{
		bOk &= Bake(TEXT("CernaStena"), P.Name, P.Mesh);
		++Count;
	}
	for (const FSjezdProp& P : SjezdGen::BuildBody())
	{
		bOk &= Bake(TEXT("Telo"), P.Name, P.Mesh);
		++Count;
	}
	// the test Sjezd.Gen.Stamp compares it with the generators
	bOk &= FFileHelper::SaveStringToFile(FString::Printf(TEXT("{\"spec_id\": \"%s\", \"geometry\": \"%08x\"}\n"), ANSI_TO_TCHAR(sjezd::SPEC_ID), SjezdGen::Fingerprint()),
		*(FPaths::ProjectContentDir() / TEXT("Generated/STAMP.json")));
	UE_LOG(LogSjezdBake, Display, TEXT("baked %d meshes, %s"), Count, bOk ? TEXT("ok") : TEXT("FAILED"));
	return bOk ? 0 : 1;
}
