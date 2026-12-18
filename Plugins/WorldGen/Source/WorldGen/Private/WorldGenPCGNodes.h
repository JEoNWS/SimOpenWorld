#pragma once

// M4: two custom PCG nodes. This file is glue (Claude's part): it moves PCG points in and out
// and calls the FWorldGenScatter rules that you write. All the decisions live in WorldGenScatter.cpp.
//
// Both nodes read the maps of the WorldGenManager that ran Generate last, so press Generate first.
// They run on the game thread and are never cached, because the maps can change without PCG knowing.

#include "CoreMinimal.h"
#include "PCGSettings.h"
#include "WorldGenPCGNodes.generated.h"

UENUM()
enum class EWorldGenPCGDebugView : uint8
{
	/** The biome's DebugColor, same colors as 5_Biome.png. */
	Biome,
	/** Gray: 0 deg black, 60 deg white. */
	Slope,
	/** Gray: dry black, wet white. */
	Moisture,
	/** Gray: the edge-fade weight of the point's own biome (TODO #3). */
	EdgeWeight,
};

/**
 * "WorldGen Biome Sample": paints every input point with a map value so you can see the maps on the real terrain.
 * Turn on the node's debug view (select it, press D) to see the colored points in the viewport.
 * Points outside the grid get density 0. Used for checkpoints 1 and 3.
 */
UCLASS(BlueprintType, ClassGroup = (Procedural))
class UWorldGenBiomeSampleSettings : public UPCGSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings", meta = (PCG_Overridable))
	EWorldGenPCGDebugView View = EWorldGenPCGDebugView::Biome;

#if WITH_EDITOR
	virtual FName GetDefaultNodeName() const override { return FName(TEXT("WorldGenBiomeSample")); }
	virtual FText GetDefaultNodeTitle() const override;
	virtual EPCGSettingsType GetType() const override { return EPCGSettingsType::Spatial; }
#endif

protected:
	virtual FPCGElementPtr CreateElement() const override;
};

/**
 * "WorldGen Scatter": decides for every input point which ScatterSet entry it becomes (TODO #1-#5).
 * Kept points get density 1, a new transform and a "Mesh" attribute; the rest get density 0.
 * Follow it with a Density Filter (lower bound 0.5) and a Static Mesh Spawner (Mesh Selector: By Attribute, "Mesh").
 */
UCLASS(BlueprintType, ClassGroup = (Procedural))
class UWorldGenScatterSettings : public UPCGSettings
{
	GENERATED_BODY()

public:
	/** Name of the attribute that receives the mesh path. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	FName MeshAttribute = TEXT("Mesh");

	/** Colors kept points with their biome's DebugColor (handy with the node's debug view). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	bool bColorByBiome = true;

#if WITH_EDITOR
	virtual FName GetDefaultNodeName() const override { return FName(TEXT("WorldGenScatter")); }
	virtual FText GetDefaultNodeTitle() const override;
	virtual EPCGSettingsType GetType() const override { return EPCGSettingsType::Spatial; }
#endif

protected:
	virtual FPCGElementPtr CreateElement() const override;
};
