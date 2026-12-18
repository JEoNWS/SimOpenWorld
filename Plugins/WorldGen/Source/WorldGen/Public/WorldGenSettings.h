#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WorldGenSettings.generated.h"

class UWorldGenBiomeSet;
class UWorldGenScatterSet;

/** Noise terrain shape. Distances are in meters. */
USTRUCT(BlueprintType)
struct FWorldGenTerrainSettings
{
	GENERATED_BODY()

	/** Wavelength of the largest hills. Bigger = wider mountains. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terrain", meta = (ClampMin = "10"))
	float FeatureSizeMeters = 2000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terrain", meta = (ClampMin = "1", ClampMax = "12"))
	int32 Octaves = 6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terrain", meta = (ClampMin = "1.1", ClampMax = "4"))
	float Lacunarity = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terrain", meta = (ClampMin = "0.05", ClampMax = "0.95"))
	float Gain = 0.5f;

	/** 0 = soft FBm hills, 1 = sharp ridged mountains. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terrain", meta = (ClampMin = "0", ClampMax = "1"))
	float RidgedBlend = 0.5f;

	/** How far domain warp pushes sample positions. 0 = no warp. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terrain", meta = (ClampMin = "0"))
	float WarpStrengthMeters = 400.f;

	/** Height of the lowest possible point. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terrain")
	float BaseHeightMeters = 0.f;

	/** Generated heights fall in [BaseHeight, BaseHeight + HeightRange]. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terrain", meta = (ClampMin = "1"))
	float HeightRangeMeters = 500.f;
};

/** Thermal erosion: material slides down slopes steeper than the talus angle. */
USTRUCT(BlueprintType)
struct FWorldGenThermalSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Thermal")
	bool bEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Thermal", meta = (ClampMin = "0", ClampMax = "500"))
	int32 Iterations = 30;

	/** Steepest stable slope. Real loose rock is about 30-40 degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Thermal", meta = (ClampMin = "1", ClampMax = "89"))
	float TalusAngleDegrees = 35.f;

	/** Fraction of the excess height moved per iteration. 0.5 is stable. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Thermal", meta = (ClampMin = "0.01", ClampMax = "0.5"))
	float Strength = 0.5f;
};

/** Droplet hydraulic erosion. Distances are in grid cells, heights in meters. */
USTRUCT(BlueprintType)
struct FWorldGenHydraulicSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydraulic")
	bool bEnabled = true;

	/** Rule of thumb: about 0.1 to 0.3 droplets per vertex. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydraulic", meta = (ClampMin = "0"))
	int32 NumDroplets = 150000;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydraulic", meta = (ClampMin = "1"))
	int32 MaxLifetime = 30;

	/** 0 = droplet follows the slope exactly, 1 = keeps its direction. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydraulic", meta = (ClampMin = "0", ClampMax = "1"))
	float Inertia = 0.05f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydraulic", meta = (ClampMin = "0"))
	float SedimentCapacityFactor = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydraulic", meta = (ClampMin = "0"))
	float MinSedimentCapacity = 0.01f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydraulic", meta = (ClampMin = "0", ClampMax = "1"))
	float ErodeSpeed = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydraulic", meta = (ClampMin = "0", ClampMax = "1"))
	float DepositSpeed = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydraulic", meta = (ClampMin = "0", ClampMax = "1"))
	float EvaporateSpeed = 0.01f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydraulic", meta = (ClampMin = "0"))
	float Gravity = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydraulic", meta = (ClampMin = "0"))
	float InitialSpeed = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hydraulic", meta = (ClampMin = "0"))
	float InitialWater = 1.f;
};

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

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terrain")
	FWorldGenTerrainSettings Terrain;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Erosion")
	FWorldGenThermalSettings Thermal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Erosion")
	FWorldGenHydraulicSettings Hydraulic;

	/** Biome rule table (M3). Create one: Content Browser > Miscellaneous > Data Asset > WorldGenBiomeSet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	TObjectPtr<UWorldGenBiomeSet> BiomeSet;

	/** How far (in cells) river water soaks into the ground around it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome", meta = (ClampMin = "0", ClampMax = "64"))
	int32 MoistureBlurRadius = 8;

	/** Temperature at height 0 m. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	float SeaLevelTemperatureC = 3.f;

	/** Degrees lost per 1000 m of climbing. Real air: about 6.5. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome", meta = (ClampMin = "0"))
	float LapseRateCPer1000m = 6.5f;

	/** Scatter rule table (M4). Create one: Content Browser > Miscellaneous > Data Asset > WorldGenScatterSet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scatter")
	TObjectPtr<UWorldGenScatterSet> ScatterSet;

	float GetWorldSizeMeters() const { return (HeightmapResolution - 1) * MetersPerVertex; }
};
