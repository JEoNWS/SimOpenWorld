#pragma once

#include "CoreMinimal.h"

class FWorldGenNoise;
struct FWorldGenHeightfield;
struct FWorldGenTerrainSettings;

/**
 * Terrain stage: noise -> heightfield.
 * Generate() (provided) handles seeding and the parallel loop; SampleHeight() (yours) shapes one point.
 */
struct WORLDGEN_API FWorldGenTerrain
{
	static void Generate(const FWorldGenTerrainSettings& Settings, int32 WorldSeed, int32 Resolution,
		float MetersPerVertex, FWorldGenHeightfield& Out);

	/**
	 * TODO(우석) #5
	 * Height in meters at a world position in meters. Must stay in [BaseHeight, BaseHeight + HeightRange].
	 * 1. Meters -> noise space: divide by FeatureSizeMeters (warp strength too).
	 * 2. Warp the position.
	 * 3. Blend FBm (remapped from about [-0.71, 0.71] to [0, 1]) and Ridged by RidgedBlend.
	 * 4. Clamp to [0, 1], then map to meters.
	 */
	static float SampleHeight(const FWorldGenNoise& Noise, const FWorldGenTerrainSettings& Settings,
		float XMeters, float YMeters);
};
