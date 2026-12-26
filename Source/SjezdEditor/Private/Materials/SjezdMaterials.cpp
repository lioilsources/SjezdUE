#include "Materials/SjezdMaterials.h"

#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionPerInstanceCustomData.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionVertexNormalWS.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Play/SjezdRun.h"
#include "SjezdSim/Spec.gen.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "View/SjezdScene.h"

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

	/** Value set on the component instead of in the material. */
	UMaterialExpression* PrimitiveData(UMaterial* M, const TCHAR* Name, int32 Slot)
	{
		auto* E = CastChecked<UMaterialExpressionScalarParameter>(Scalar(M, Name, 0.0f));
		E->bUseCustomPrimitiveData = true;
		E->PrimitiveDataIndex = Slot;
		return E;
	}

	UMaterialExpression* Coordinates(UMaterial* M, int32 Channel)
	{
		auto* E = Node<UMaterialExpressionTextureCoordinate>(M);
		E->CoordinateIndex = Channel;
		return E;
	}

	/** Z of a vector. */
	UMaterialExpression* Component(UMaterial* M, UMaterialExpression* From)
	{
		auto* E = Node<UMaterialExpressionComponentMask>(M);
		E->R = E->G = E->A = false;
		E->B = true;
		verify(Lib::ConnectMaterialExpressions(From, TEXT(""), E, TEXT("")));
		return E;
	}

	void Constant(UMaterial* M, float Value, EMaterialProperty Property)
	{
		auto* C = Node<UMaterialExpressionConstant>(M);
		C->R = Value;
		verify(Lib::ConnectMaterialProperty(C, TEXT(""), Property));
	}

	struct FPin
	{
		const TCHAR* Name;
		UMaterialExpression* From;
		const TCHAR* Output = TEXT("");
	};
	struct FOut
	{
		const TCHAR* Name;
		ECustomMaterialOutputType Type;
		EMaterialProperty Property;
	};

	UMaterialExpressionCustom* Code(UMaterial* M, const FString& Text, ECustomMaterialOutputType Type, TConstArrayView<FPin> Pins, TConstArrayView<FOut> Outs = {})
	{
		auto* Custom = Node<UMaterialExpressionCustom>(M);
		Custom->Code = Text;
		Custom->OutputType = Type;
		Custom->Inputs.Reset();
		for (const FPin& P : Pins) Custom->Inputs.Add({P.Name});
		for (const FOut& O : Outs) Custom->AdditionalOutputs.Add({O.Name, O.Type});
		Custom->RebuildOutputs();
		for (const FPin& P : Pins) verify(Lib::ConnectMaterialExpressions(P.From, P.Output, Custom, P.Name));
		for (const FOut& O : Outs) verify(Lib::ConnectMaterialProperty(Custom, O.Name, O.Property));
		return Custom;
	}

	/** Body from Shaders/<Name>.hlsl with the noise functions in front. */
	UMaterialExpressionCustom* File(UMaterial* M, const TCHAR* Name, ECustomMaterialOutputType Type, TConstArrayView<FPin> Pins, TConstArrayView<FOut> Outs = {})
	{
		FString Noise, Body;
		verify(FFileHelper::LoadFileToString(Noise, *(FPaths::ProjectDir() / TEXT("Shaders/Noise.hlsl"))));
		verify(FFileHelper::LoadFileToString(Body, *(FPaths::ProjectDir() / TEXT("Shaders") / FString(Name) + TEXT(".hlsl"))));
		UMaterialExpressionCustom* Custom = Code(M, Body, Type, Pins, Outs);
		Custom->Preamble = Noise;
		return Custom;
	}

	/** Colour times the glow, so that gates and nets stay readable against the low sun. */
	void ConnectGlow(UMaterial* M, UMaterialExpression* Color, UMaterialExpression* Glow)
	{
		auto* Product = Node<UMaterialExpressionMultiply>(M);
		verify(Lib::ConnectMaterialExpressions(Color, TEXT(""), Product, TEXT("A")));
		verify(Lib::ConnectMaterialExpressions(Glow, TEXT(""), Product, TEXT("B")));
		verify(Lib::ConnectMaterialProperty(Product, TEXT(""), MP_EmissiveColor));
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
		auto* VertexColor = Node<UMaterialExpressionVertexColor>(M);
		auto* Custom = Code(M, TrackCode, CMOT_Float3, {
			{TEXT("UV"), Coordinates(M, 0)},
			{TEXT("Mask"), VertexColor},
			{TEXT("Lip"), VertexColor, TEXT("A")},
			{TEXT("Tint"), Vector(M, TEXT("Tint"), FLinearColor::White)},
			{TEXT("Band"), Scalar(M, TEXT("Band"), 0.0f)},
			{TEXT("Lines"), Vector(M, TEXT("Lines"), FLinearColor(-9, -9, 0))},
		});
		verify(Lib::ConnectMaterialProperty(Custom, TEXT(""), MP_BaseColor));
		ConnectGlow(M, Custom, Scalar(M, TEXT("Glow"), 0.0f));
		Constant(M, 0.9f, MP_Roughness);
		Constant(M, 0.1f, MP_Specular);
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

	UMaterial* Snow()
	{
		UMaterial* M = NewMaterial(TEXT("M_Snih"));
		auto* Color = Node<UMaterialExpressionVertexColor>(M);
		auto* Custom = File(M, TEXT("Snih"), CMOT_Float3, {
			{TEXT("UV"), Coordinates(M, 0)},
			{TEXT("UV1"), Coordinates(M, 1)},
			{TEXT("Mask"), Color},
			{TEXT("MaskA"), Color, TEXT("A")},
			{TEXT("Finish"), Scalar(M, TEXT("Finish"), FSjezdTracks::Get().Piste.s_fin)},
			{TEXT("ShowMask"), PrimitiveData(M, TEXT("ShowMask"), ASjezdScene::MaskSlot)},
		}, {
			{TEXT("Normal"), CMOT_Float3, MP_Normal},
			{TEXT("Roughness"), CMOT_Float1, MP_Roughness},
			{TEXT("Specular"), CMOT_Float1, MP_Specular},
			{TEXT("Emissive"), CMOT_Float3, MP_EmissiveColor},
		});
		verify(Lib::ConnectMaterialProperty(Custom, TEXT(""), MP_BaseColor));
		return M;
	}

	UMaterial* Mountains()
	{
		UMaterial* M = NewMaterial(TEXT("M_Hory"));
		auto* Custom = File(M, TEXT("Hory"), CMOT_Float3, {
			{TEXT("UV"), Coordinates(M, 0)},
			{TEXT("Up"), Component(M, Node<UMaterialExpressionVertexNormalWS>(M))},
			{TEXT("UV1"), Coordinates(M, 1)},
			{TEXT("TreeLine"), Scalar(M, TEXT("TreeLine"), -110.0f)},
		}, {{TEXT("Normal"), CMOT_Float3, MP_Normal}});
		verify(Lib::ConnectMaterialProperty(Custom, TEXT(""), MP_BaseColor));
		Constant(M, 0.85f, MP_Roughness);
		Constant(M, 0.2f, MP_Specular);
		return M;
	}

	UMaterial* Props()
	{
		UMaterial* M = NewMaterial(TEXT("M_Kulisy"));
		M->TwoSided = true;
		M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
		auto* Color = Node<UMaterialExpressionVertexColor>(M);
		auto* Custom = File(M, TEXT("Kulisy"), CMOT_Float3, {
			{TEXT("Mask"), Color},
			{TEXT("MaskA"), Color, TEXT("A")},
			{TEXT("Up"), Component(M, Node<UMaterialExpressionVertexNormalWS>(M))},
		});
		verify(Lib::ConnectMaterialProperty(Custom, TEXT(""), MP_BaseColor));
		ConnectGlow(M, Custom, PrimitiveData(M, TEXT("Glow"), ASjezdScene::GlowSlot));
		Constant(M, 0.7f, MP_Roughness);
		Constant(M, 0.25f, MP_Specular);
		return M;
	}

	UMaterial* Ice()
	{
		UMaterial* M = NewMaterial(TEXT("M_Led"));
		M->TwoSided = true;
		auto* Custom = File(M, TEXT("Led"), CMOT_Float3, {
			{TEXT("UV"), Coordinates(M, 0)},
			{TEXT("UV1"), Coordinates(M, 1)},
			{TEXT("Mask"), Node<UMaterialExpressionVertexColor>(M)},
			{TEXT("Lines"), Vector(M, TEXT("Lines"), FLinearColor(sjezd::ICE_CLOCK, FSjezdTracks::Get().Trough.s_fin, 0.0f))},
		}, {
			{TEXT("Normal"), CMOT_Float3, MP_Normal},
			{TEXT("Roughness"), CMOT_Float1, MP_Roughness},
		});
		verify(Lib::ConnectMaterialProperty(Custom, TEXT(""), MP_BaseColor));
		Constant(M, 0.6f, MP_Specular);
		return M;
	}

	UMaterial* Concrete()
	{
		UMaterial* M = NewMaterial(TEXT("M_Beton"));
		M->TwoSided = true;
		auto* Custom = File(M, TEXT("Beton"), CMOT_Float3, {
			{TEXT("Pos"), Node<UMaterialExpressionWorldPosition>(M)},
			{TEXT("Up"), Component(M, Node<UMaterialExpressionVertexNormalWS>(M))},
		});
		verify(Lib::ConnectMaterialProperty(Custom, TEXT(""), MP_BaseColor));
		Constant(M, 0.9f, MP_Roughness);
		Constant(M, 0.2f, MP_Specular);
		return M;
	}

	UMaterial* Panel()
	{
		UMaterial* M = NewMaterial(TEXT("M_Panel"));
		M->BlendMode = BLEND_Translucent;
		M->SetShadingModel(MSM_Unlit);
		M->TwoSided = true;
		auto* Custom = File(M, TEXT("Panel"), CMOT_Float1, {{TEXT("UV"), Coordinates(M, 0)}}, {{TEXT("Color"), CMOT_Float3, MP_EmissiveColor}});
		verify(Lib::ConnectMaterialProperty(Custom, TEXT(""), MP_Opacity));
		return M;
	}

	UMaterial* Net()
	{
		UMaterial* M = NewMaterial(TEXT("M_Sit"));
		M->TwoSided = true;
		M->BlendMode = BLEND_Masked;
		M->DitherOpacityMask = true;
		auto* Color = Node<UMaterialExpressionVertexColor>(M);
		verify(Lib::ConnectMaterialProperty(Color, TEXT(""), MP_BaseColor));
		verify(Lib::ConnectMaterialProperty(File(M, TEXT("Sit"), CMOT_Float1, {{TEXT("UV"), Coordinates(M, 0)}}), TEXT(""), MP_OpacityMask));
		ConnectGlow(M, Color, Scalar(M, TEXT("Glow"), 0.25f));
		Constant(M, 0.8f, MP_Roughness);
		return M;
	}

	/** Snow dust: soft disc, opacity per instance. */
	UMaterial* Spray()
	{
		UMaterial* M = NewMaterial(TEXT("M_Sprska"));
		M->BlendMode = BLEND_Translucent;
		M->SetShadingModel(MSM_Unlit);
		M->TwoSided = true;
		M->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
		// sunlit top, blue shade below: plain white would vanish against the snow
		auto* Ball = Code(M, TEXT("return lerp(float3(0.20, 0.29, 0.42), float3(2.2, 2.3, 2.4), smoothstep(0.25, 0.70, UV.x));"), CMOT_Float3, {{TEXT("UV"), Coordinates(M, 0)}});
		verify(Lib::ConnectMaterialProperty(Ball, TEXT(""), MP_EmissiveColor));
		auto* Alpha = Node<UMaterialExpressionPerInstanceCustomData>(M);
		auto* Disc = Code(M, TEXT("float R = saturate(1.0 - length(UV - 0.5) * 2.0); return Alpha * R * R * (3.0 - 2.0 * R);"), CMOT_Float1,
			{{TEXT("UV"), Coordinates(M, 0)}, {TEXT("Alpha"), Alpha}});
		verify(Lib::ConnectMaterialProperty(Disc, TEXT(""), MP_Opacity));
		return M;
	}
}

bool SjezdMaterials::BuildAll()
{
	using namespace SjezdMaterialsDetail;
	bool bOk = true;
	for (UMaterial* M : {Track(), Ghost(), Snow(), Mountains(), Props(), Net(), Spray(), Ice(), Concrete(), Panel()})
	{
		const bool bSaved = Save(M);
		UE_LOG(LogTemp, Display, TEXT("%s %s"), bSaved ? TEXT("saved") : TEXT("FAILED"), *M->GetPackage()->GetName());
		bOk &= bSaved;
	}
	return bOk;
}
