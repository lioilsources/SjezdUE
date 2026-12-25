// Both tracks and the ghost, built from the generators when the map loads (plan ch. 10.2). No collisions.
#pragma once

#include "GameFramework/Actor.h"
#include "Play/SjezdRun.h"
#include "SjezdTrackActor.generated.h"

class UDynamicMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

UCLASS()
class ASjezdTrackActor : public AActor
{
	GENERATED_BODY()

public:
	ASjezdTrackActor();
	virtual void BeginPlay() override;

	void Show(ESjezdDiscipline Discipline);
	/** Silhouette standing on the surface; fades out near the eye so that it never blocks the view. */
	void PlaceGhost(ESjezdDiscipline Discipline, const FSjezdPose& Pose, const FVector& Eye, bool bVisible);

private:
	void Build(const TArray<struct FSjezdMesh>& Meshes, const FVector4f& Lines, TArray<TObjectPtr<UDynamicMeshComponent>>& Out);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UDynamicMeshComponent>> Piste;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UDynamicMeshComponent>> Trough;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Ghost;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GhostMaterial;
};
