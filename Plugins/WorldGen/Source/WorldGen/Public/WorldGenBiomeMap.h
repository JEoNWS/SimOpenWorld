#pragma once

#include "CoreMinimal.h"
#include "WorldGenBiomeSet.h"

struct FWorldGenHeightfield;

/** M3: picks one biome per cell from the rule table. */
struct WORLDGEN_API FWorldGenBiomeMap
{
	/**
	 * TODO(우석) #4
	 * True when all four values are inside the rule's ranges (min <= value <= max).
	 */
	static bool Matches(const FWorldGenBiomeRule& Rule, float HeightM, float SlopeDeg, float Moisture, float TemperatureC);

	/**
	 * TODO(우석) #5
	 * For each cell: the index of the matching rule with the highest Priority.
	 * Equal priority: the earlier rule wins. Nothing matches: 0 (the fallback).
	 * All maps have the same size. OutBiome gets one entry per cell.
	 */
	static void Classify(const TArray<FWorldGenBiomeRule>& Rules,
		const FWorldGenHeightfield& Height, const FWorldGenHeightfield& Slope,
		const FWorldGenHeightfield& Moisture, const FWorldGenHeightfield& Temperature,
		TArray<uint8>& OutBiome);
};
