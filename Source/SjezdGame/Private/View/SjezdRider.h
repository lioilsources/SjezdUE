// What the rider sees of themselves and stirs up: body parts and snow dust (plan ch. 11.5).
#pragma once

#include "GameFramework/Actor.h"
#include "Play/SjezdCamera.h"
#include "SjezdRider.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMeshComponent;

UCLASS()
class ASjezdRider : public AActor
{
	GENERATED_BODY()

public:
	ASjezdRider();

	void Update(ESjezdDiscipline Discipline, const FSjezdPose& Pose, const FSjezdLive& Live, const FSjezdView& View, double Aspect, double Dt);
	/** A new run starts without the old dust. */
	void Clear();

private:
	void PlaceBody(ESjezdDiscipline Discipline, double Post, const FSjezdView& View, double Aspect);
	void EmitSpray(const FSjezdPose& Pose, const FSjezdLive& Live, double Dt);
	void EmitChips(ESjezdDiscipline Discipline, const FSjezdPose& Pose, const FSjezdLive& Live, double Dt);
	void MoveDust(const FSjezdPose& Pose, const FSjezdView& View, double Dt);

	struct FGrain
	{
		FVector Pos = FVector::ZeroVector, Vel = FVector::ZeroVector;
		float Size = 0.0f, Life = 0.0f, Age = 0.0f, Alpha = 0.0f;
	};

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Body;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Dust;
	/** Spray first, then the crystals floating in the air around the eye. */
	TArray<FGrain> Grains;
	TArray<FTransform> Places;
	TArray<float> Alphas;
	int32 Next = 0;
	double Owed = 0.0;
	int32 Hits = 0;
	FRandomStream Random{4};
};
