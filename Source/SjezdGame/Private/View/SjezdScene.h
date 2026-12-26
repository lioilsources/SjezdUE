// Baked scenery of one track, saved in the map by the SjezdLevels commandlet (plan ch. 10.4).
#pragma once

#include "GameFramework/Actor.h"
#include "SjezdScene.generated.h"

class UInstancedStaticMeshComponent;
class UMeshComponent;
class UStaticMesh;

UCLASS()
class SJEZDGAME_API ASjezdScene : public AActor
{
	GENERATED_BODY()

public:
	/** Custom primitive data read by the materials. */
	static constexpr int32 MaskSlot = 0, GlowSlot = 1;

	ASjezdScene();

	/** The ice trough, otherwise the piste. */
	UPROPERTY()
	bool bTrough = false;

	/** One mesh at the origin, or instances when there are places given. Cull in metres, 0 = never. */
	UMeshComponent* Add(UStaticMesh* Mesh, const TArray<FTransform>& Places, double Cull, bool bShadow, float Glow);
	/** Tools: paints the snow in one flat colour. */
	void ShowSnowMask(bool bOn);

private:
	UPROPERTY()
	TArray<TObjectPtr<UMeshComponent>> Parts;
};
