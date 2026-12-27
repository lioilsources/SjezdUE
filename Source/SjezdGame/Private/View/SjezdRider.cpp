#include "View/SjezdRider.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "SjezdUnits.h"
#include "UObject/ConstructorHelpers.h"

using SjezdUnits::CM;

namespace SjezdRiderDetail
{
	/** Placed by screen position as on the web (src/render/body.ts), so the parts stay put while the FOV breathes. */
	struct FPart
	{
		ESjezdDiscipline Discipline;
		const TCHAR* Mesh;
		double X, Y, YPost, Depth, MinPost, Size; // screen -1..1, depth [m]
		bool bMirror;
	};
	const FPart Parts[] = {
		{ESjezdDiscipline::Sjezd, TEXT("Lyze"), -0.17, -1.02, -0.98, 1.1, 0.0, 0.66, false},
		{ESjezdDiscipline::Sjezd, TEXT("Lyze"), 0.17, -1.02, -0.98, 1.1, 0.0, 0.66, false},
		{ESjezdDiscipline::Sjezd, TEXT("Ruka"), -0.42, -1.6, -0.86, 0.62, 0.1, 0.72, true},
		{ESjezdDiscipline::Sjezd, TEXT("Ruka"), 0.42, -1.6, -0.86, 0.62, 0.1, 0.72, false},
		{ESjezdDiscipline::Bob, TEXT("Kapota"), 0.0, -0.90, -0.90, 0.9, 0.0, 1.0, false},
		{ESjezdDiscipline::Skeleton, TEXT("Helma"), 0.0, 1.02, 1.02, 0.9, 0.0, 1.0, false},
		{ESjezdDiscipline::Sane, TEXT("Bota"), -0.13, -0.92, -0.92, 1.0, 0.0, 1.0, false},
		{ESjezdDiscipline::Sane, TEXT("Bota"), 0.13, -0.92, -0.92, 1.0, 0.0, 1.0, false},
	};

	constexpr int32 SprayGrains = 1400, AirGrains = 220;
	constexpr double AirBox = 7.0; // half size of the box with floating crystals [m]
	constexpr double PerSkidV = 120.0, PerBrakeV = 90.0, MaxRate = 2200.0;
	constexpr double ChipsPerHitV = 90.0, ChipsStab = 160.0, MaxChips = 300.0;
}

ASjezdRider::ASjezdRider()
{
	using namespace SjezdRiderDetail;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	int32 I = 0;
	for (const FPart& P : Parts)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("%s%d"), P.Mesh, I++));
		C->SetupAttachment(RootComponent);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->bAffectDistanceFieldLighting = false;
		C->SetVisibility(false);
		Body.Add(C);
	}
	Dust = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Dust"));
	Dust->SetupAttachment(RootComponent);
	Dust->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Dust->SetCastShadow(false);
	Dust->bAffectDistanceFieldLighting = false;
	Dust->SetNumCustomDataFloats(1);
}

void ASjezdRider::Update(ESjezdDiscipline Discipline, const FSjezdPose& Pose, const FSjezdLive& Live, const FSjezdView& View, double Aspect, double Dt)
{
	using namespace SjezdRiderDetail;
	if (Grains.IsEmpty())
	{
		for (int32 I = 0; I < UE_ARRAY_COUNT(Parts); ++I)
		{
			Body[I]->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Generated/Telo/SM_%s.SM_%s"), Parts[I].Mesh, Parts[I].Mesh)));
		}
		Dust->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")));
		Dust->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Sprska.M_Sprska")));
		Grains.SetNum(SprayGrains + AirGrains);
		Places.Init(FTransform(FQuat::Identity, View.Eye, FVector::ZeroVector), Grains.Num());
		Alphas.SetNumZeroed(Grains.Num());
		Dust->AddInstances(Places, false, true);
		for (int32 I = SprayGrains; I < Grains.Num(); ++I)
		{
			Grains[I].Pos = View.Eye + FVector(Random.FRandRange(-1.0, 1.0), Random.FRandRange(-1.0, 1.0), Random.FRandRange(-1.0, 1.0)) * (AirBox * CM);
			Grains[I].Vel = FVector(Random.FRandRange(-60.0, 60.0), Random.FRandRange(-60.0, 60.0), Random.FRandRange(-50.0, 10.0));
			Grains[I].Size = Random.FRandRange(0.5f, 1.4f);
		}
	}
	PlaceBody(Discipline, Pose.Post, View, Aspect);
	if (Discipline == ESjezdDiscipline::Sjezd && !Pose.bAir) EmitSpray(Pose, Live, Dt);
	if (Discipline != ESjezdDiscipline::Sjezd) EmitChips(Discipline, Pose, Live, Dt);
	MoveDust(Pose, View, Dt);
}

void ASjezdRider::Clear()
{
	for (int32 I = 0; I < FMath::Min(Grains.Num(), SjezdRiderDetail::SprayGrains); ++I) Grains[I].Life = 0.0f;
	Owed = 0.0;
	Hits = 0;
}

void ASjezdRider::PlaceBody(ESjezdDiscipline Discipline, double Post, const FSjezdView& View, double Aspect)
{
	using namespace SjezdRiderDetail;
	const double Th = FMath::Tan(FMath::DegreesToRadians(View.Fov) / 2.0), Tv = Th / Aspect, Scale = FMath::Min(Th, Tv) / 0.6;
	// the parts are sized by the shorter side; on a tall screen they need the spacing of a 16:10 one
	const double Side = Aspect < 1.0 ? 1.6 * Th : Th;
	// the bottom of a tall view reaches under the snow: nearer and smaller looks the same and stays above it
	const double Near = Aspect < 1.0 ? 0.35 : 1.0;
	for (int32 I = 0; I < UE_ARRAY_COUNT(Parts); ++I)
	{
		const FPart& P = Parts[I];
		const bool bShow = P.Discipline == Discipline && Post >= P.MinPost;
		Body[I]->SetVisibility(bShow);
		if (!bShow) continue;
		// the cowl and the skis are cut off by the bottom edge, their rear ends must stay below it
		const double Drop = Aspect >= 1.0 || P.Y > 0.0 ? 0.0 : Discipline == ESjezdDiscipline::Bob ? 0.24 : 0.05;
		const FVector Local = FVector(1.0, P.X * Side, (FMath::Lerp(P.Y, P.YPost, Post) - Drop) * Tv) * (P.Depth * Near * CM);
		Body[I]->SetWorldTransform(FTransform(View.Rot, View.Eye + View.Rot.RotateVector(Local), FVector(1.0, P.bMirror ? -1.0 : 1.0, 1.0) * (Scale * Near * P.Size)));
	}
}

void ASjezdRider::EmitSpray(const FSjezdPose& Pose, const FSjezdLive& Live, double Dt)
{
	using namespace SjezdRiderDetail;
	// carving throws a little as well, a skid or the brake a lot
	const double Carve = FMath::Clamp((FMath::Abs(Live.ALat) - 4.0) / 14.0, 0.0, 1.0) * 0.35;
	Owed += FMath::Min(MaxRate, (PerSkidV * (Live.Skid + Carve) + PerBrakeV * Live.Brake) * Pose.V) * Dt;
	if (Pose.V < 1.0) Owed = 0.0;
	const FSjezdContact At = SjezdCamera::ContactOf(ESjezdDiscipline::Sjezd, Pose);
	const FVector Right = FVector::CrossProduct(FVector::UpVector, At.Forward).GetSafeNormal();
	for (; Owed >= 1.0; Owed -= 1.0)
	{
		// outwards of the turn, on both sides when braking straight
		const double Side = FMath::Abs(Live.ALat) > 1.0 ? -FMath::Sign(Live.ALat) : Random.FRand() < 0.5f ? -1.0 : 1.0;
		FGrain& G = Grains[Next];
		Next = (Next + 1) % SprayGrains;
		G.Pos = At.Pos + At.Forward * Random.FRandRange(40.0, 190.0) + Right * (Side * Random.FRandRange(10.0, 45.0)) - At.Forward * (Pose.V * CM * Dt * Random.FRand());
		G.Vel = At.Forward * (Pose.V * CM * Random.FRandRange(0.78, 1.02)) + Right * (Side * Random.FRandRange(120.0, 560.0)) + FVector::UpVector * Random.FRandRange(80.0, 520.0);
		G.Size = Random.FRandRange(3.0f, 15.0f);
		G.Life = Random.FRandRange(0.35f, 0.8f);
		G.Age = 0.0f;
		G.Alpha = Random.FRandRange(0.35f, 0.85f);
	}
}

void ASjezdRider::EmitChips(ESjezdDiscipline Discipline, const FSjezdPose& Pose, const FSjezdLive& Live, double Dt)
{
	using namespace SjezdRiderDetail;
	const bool bHit = Live.Hits > Hits;
	Hits = Live.Hits;
	if (bHit) Owed += FMath::Min(MaxChips, ChipsPerHitV * FMath::Abs(Live.HitV));
	if (Live.bStab) Owed += ChipsStab * Dt;
	const FSjezdContact At = SjezdCamera::ContactOf(Discipline, Pose);
	const FVector Right = FVector::CrossProduct(At.Up, At.Forward).GetSafeNormal();
	for (; Owed >= 1.0; Owed -= 1.0)
	{
		// off the wall it touched, from both runners while stabilising
		const double Side = bHit ? FMath::Sign(Live.HitV) : Random.FRand() < 0.5f ? -1.0 : 1.0;
		FGrain& G = Grains[Next];
		Next = (Next + 1) % SprayGrains;
		G.Pos = At.Pos + At.Forward * Random.FRandRange(30.0, 220.0) + Right * (Side * Random.FRandRange(22.0, 36.0)) + At.Up * Random.FRandRange(2.0, bHit ? 40.0 : 6.0);
		G.Vel = At.Forward * (Pose.V * CM * Random.FRandRange(0.72, 1.0)) - Right * (Side * Random.FRandRange(-40.0, 260.0)) + At.Up * Random.FRandRange(60.0, 380.0);
		G.Size = Random.FRandRange(0.8f, 4.0f);
		G.Life = Random.FRandRange(0.3f, 0.7f);
		G.Age = 0.0f;
		G.Alpha = Random.FRandRange(0.6f, 1.0f);
	}
}

void ASjezdRider::MoveDust(const FSjezdPose& Pose, const FSjezdView& View, double Dt)
{
	using namespace SjezdRiderDetail;
	const FQuat Facing = FRotationMatrix::MakeFromZX(-View.Rot.Vector(), View.Rot.RotateVector(FVector::UpVector)).ToQuat();
	const double Box = AirBox * CM;
	const float AirAlpha = 0.55f * FMath::Clamp(Pose.V / 25.0, 0.15, 1.0);
	for (int32 I = 0; I < Grains.Num(); ++I)
	{
		FGrain& G = Grains[I];
		if (I < SprayGrains)
		{
			G.Age += Dt;
			if (G.Age >= G.Life)
			{
				Alphas[I] = 0.0f;
				Places[I].SetScale3D(FVector::ZeroVector);
				continue;
			}
			G.Vel += (FVector(0.0, 0.0, -981.0) - G.Vel * 1.6) * Dt;
			G.Pos += G.Vel * Dt;
			const float T = G.Age / G.Life;
			Alphas[I] = G.Alpha * (1.0f - T) * FMath::Min(1.0f, FVector::Distance(G.Pos, View.Eye) / 90.0f);
			Places[I] = FTransform(Facing, G.Pos, FVector(G.Size * (1.0f + 2.0f * T) / 100.0f));
			continue;
		}
		// crystals: the box travels with the eye, whoever leaves it returns on the other side
		G.Pos += G.Vel * Dt;
		for (int32 A = 0; A < 3; ++A) G.Pos[A] = View.Eye[A] + FMath::Wrap(G.Pos[A] - View.Eye[A], -Box, Box);
		const double D = FVector::Distance(G.Pos, View.Eye);
		Alphas[I] = AirAlpha * FMath::Clamp((D - 60.0) / 120.0, 0.0, 1.0) * FMath::Clamp((Box - D) / 200.0, 0.0, 1.0);
		Places[I] = FTransform(Facing, G.Pos, FVector(G.Size / 100.0f));
	}
	Dust->SetCustomData(0, Grains.Num() - 1, Alphas, false);
	Dust->BatchUpdateInstancesTransforms(0, Places, true, true, false);
}
