#include "Materials/SjezdMaterials.h"

#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace SjezdMaterialsDetail
{
	using Lib = UMaterialEditingLibrary;

	UMaterial* NewMaterial(const TCHAR* Name)
	{
		UPackage* Package = CreatePackage(*(FString(TEXT("/Game/Materials/")) + Name));
		Package->MarkAsFullyLoaded(); // an existing file must not be merged in
		return NewObject<UMaterial>(Package, Name, RF_Public | RF_Standalone);
	}

	bool Save(UMaterial* Material)
	{
		const TArray<FString> Errors = Lib::RecompileMaterial(Material);
		for (const FString& E : Errors) UE_LOG(LogTemp, Error, TEXT("%s: %s"), *Material->GetName(), *E);
		UPackage* Package = Material->GetPackage();
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		return UPackage::SavePackage(Package, Material, *FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension()), Args)
			&& Errors.IsEmpty();
	}

	template <typename T>
	T* Node(UMaterial* M) { return CastChecked<T>(Lib::CreateMaterialExpression(M, T::StaticClass())); }

	UMaterialExpression* Vector(UMaterial* M, const TCHAR* Name, const FLinearColor& Default)
	{
		auto* E = Node<UMaterialExpressionVectorParameter>(M);
		E->ParameterName = Name;
		E->DefaultValue = Default;
		return E;
	}

	UMaterialExpression* Scalar(UMaterial* M, const TCHAR* Name, float Default)
	{
		auto* E = Node<UMaterialExpressionScalarParameter>(M);
		E->ParameterName = Name;
		E->DefaultValue = Default;
		return E;
	}

	/** Grey look of the web M0 and M1: bands along the track, from UV0 = (u, s) in metres and the vertex colours. */
	const TCHAR* const TrackCode = TEXT(R"(
if (Band <= 0) return Tint;
float3 c = Tint * (frac(UV.y / Band * 0.5) < 0.5 ? 1.0 : 0.62);
c = lerp(c, c * float3(0.72, 0.88, 1.02), saturate(Mask.r * 2.5)); // ice
c = lerp(c, float3(0.21, 0.27, 0.26), Mask.b);                     // deep snow
c = lerp(c, float3(0.35, 0.50, 0.95), Lip);
c *= Mask.g;
if (abs(UV.y - Lines.x) < 0.5 || abs(UV.y - Lines.y) < 0.5) c = float3(0.70, 0.02, 0.012); // clock and finish lines
return c;
)");

	UMaterial* Track()
	{
		UMaterial* M = NewMaterial(TEXT("M_Seda"));
		M->TwoSided = true;
		auto* Custom = Node<UMaterialExpressionCustom>(M);
		Custom->Code = TrackCode;
		Custom->OutputType = CMOT_Float3;
		Custom->Inputs.Reset();
		auto* VertexColor = Node<UMaterialExpressionVertexColor>(M);
		struct FPin { const TCHAR* Name; UMaterialExpression* From; const TCHAR* Output; };
		const FPin Pins[] = {
			{TEXT("UV"), Node<UMaterialExpressionTextureCoordinate>(M), TEXT("")},
			{TEXT("Mask"), VertexColor, TEXT("")},
			{TEXT("Lip"), VertexColor, TEXT("A")},
			{TEXT("Tint"), Vector(M, TEXT("Tint"), FLinearColor::White), TEXT("")},
			{TEXT("Band"), Scalar(M, TEXT("Band"), 0.0f), TEXT("")},
			{TEXT("Lines"), Vector(M, TEXT("Lines"), FLinearColor(-9, -9, 0)), TEXT("")},
		};
		for (const FPin& P : Pins) Custom->Inputs.Add({P.Name});
		for (const FPin& P : Pins) verify(Lib::ConnectMaterialExpressions(P.From, P.Output, Custom, P.Name));
		verify(Lib::ConnectMaterialProperty(Custom, TEXT(""), MP_BaseColor));
		// gates and nets must stay readable against the low sun
		auto* Glow = Node<UMaterialExpressionMultiply>(M);
		verify(Lib::ConnectMaterialExpressions(Custom, TEXT(""), Glow, TEXT("A")));
		verify(Lib::ConnectMaterialExpressions(Scalar(M, TEXT("Glow"), 0.0f), TEXT(""), Glow, TEXT("B")));
		verify(Lib::ConnectMaterialProperty(Glow, TEXT(""), MP_EmissiveColor));
		for (const auto& [Value, Property] : {TPair<float, EMaterialProperty>(0.9f, MP_Roughness), {0.1f, MP_Specular}})
		{
			auto* C = Node<UMaterialExpressionConstant>(M);
			C->R = Value;
			verify(Lib::ConnectMaterialProperty(C, TEXT(""), Property));
		}
		return M;
	}

	UMaterial* Ghost()
	{
		UMaterial* M = NewMaterial(TEXT("M_SedaDuch"));
		M->BlendMode = BLEND_Translucent;
		M->SetShadingModel(MSM_Unlit);
		verify(Lib::ConnectMaterialProperty(Vector(M, TEXT("Tint"), FLinearColor(0.07f, 0.60f, 0.90f)), TEXT(""), MP_EmissiveColor));
		verify(Lib::ConnectMaterialProperty(Scalar(M, TEXT("Opacity"), 0.35f), TEXT(""), MP_Opacity));
		return M;
	}
}

bool SjezdMaterials::BuildAll()
{
	bool bOk = true;
	for (UMaterial* M : {SjezdMaterialsDetail::Track(), SjezdMaterialsDetail::Ghost()})
	{
		const bool bSaved = SjezdMaterialsDetail::Save(M);
		UE_LOG(LogTemp, Display, TEXT("%s %s"), bSaved ? TEXT("saved") : TEXT("FAILED"), *M->GetPackage()->GetName());
		bOk &= bSaved;
	}
	return bOk;
}
