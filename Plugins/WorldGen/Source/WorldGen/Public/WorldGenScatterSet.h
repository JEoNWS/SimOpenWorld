#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WorldGenScatterSet.generated.h"

class UStaticMesh;

/**
 * One kind of thing to scatter (a tree, a bush, a rock) inside one biome.
 *
 * Density is "what fraction of the sample points in this biome become this mesh".
 * Example: the PCG Surface Sampler makes 1 point per 50 m2, Tree.Density = 0.5
 * -> about 1 tree per 100 m2 in the middle of a forest.
 */
USTRUCT(BlueprintType)
struct FWorldGenScatterEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter")
	FName Name = TEXT("Entry");

	/** Must match a Name in the BiomeSet (e.g. Forest). Matched by name so reordering biomes does not break scatter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter")
	FName Biome = TEXT("Grassland");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter")
	TSoftObjectPtr<UStaticMesh> Mesh;

	/** 0..1. Fraction of sample points that become this mesh. If a biome's entries add up to more than 1, they are scaled down. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter", meta = (ClampMin = "0", ClampMax = "1"))
	float Density = 0.1f;

	/** Degrees. Only placed where the ground slope is inside this range. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter")
	FFloatInterval SlopeRange = FFloatInterval(0.f, 90.f);

	/** Uniform scale, picked at random between Min and Max. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter")
	FFloatInterval ScaleRange = FFloatInterval(1.f, 1.f);

	/** 0 = stands straight up (trees), 1 = lies along the ground (rocks). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter", meta = (ClampMin = "0", ClampMax = "1"))
	float AlignToNormal = 0.f;
};

/**
 * The scatter rule table (M4). Like the BiomeSet, the rules live in data, not in the PCG graph:
 * tune them on a small sample area, then the same table covers the whole map
 * (and can be exported for Houdini later).
 *
 * A new asset starts with placeholder entries that use engine basic shapes
 * (cone = tree, sphere = bush, cube = rock, cylinder = reed) so something shows up right away.
 */
UCLASS(BlueprintType)
class WORLDGEN_API UWorldGenScatterSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UWorldGenScatterSet();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter")
	TArray<FWorldGenScatterEntry> Entries;

	/** How far (in cells) density fades out toward a biome's border. 0 = hard edge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter", meta = (ClampMin = "0", ClampMax = "64"))
	int32 EdgeFadeCells = 6;
};
