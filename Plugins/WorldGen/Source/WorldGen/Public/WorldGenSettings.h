#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WorldGenSettings.generated.h"

/**
 * All inputs of one generated world. Same asset + same seed = same world.
 *
 * Rules live in data assets (not in code or graphs alone) so they can be tuned on a small
 * hand-made sample area first, then applied to the whole map, and later exported for Houdini.
 */
UCLASS(BlueprintType)
class WORLDGEN_API UWorldGenSettings : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Master seed. Every stage derives its own seed from this (see FWorldGenRandom). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	int32 WorldSeed = 1337;

	/**
	 * Heightmap vertices per side. Use a Landscape-friendly size:
	 * 1009 (~1 km test), 2017 (~2 km), 4033 (~4 km, target for this step).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World", meta = (ClampMin = "64", ClampMax = "8161"))
	int32 HeightmapResolution = 1009;

	/** Distance between heightmap vertices, in meters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World", meta = (ClampMin = "0.25"))
	float MetersPerVertex = 1.f;

	/** Height range mapped onto the 16-bit heightmap, in meters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	float MinHeightMeters = -100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	float MaxHeightMeters = 700.f;

	float GetWorldSizeMeters() const { return (HeightmapResolution - 1) * MetersPerVertex; }
};
