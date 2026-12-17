#pragma once

#include "CoreMinimal.h"
#include "WorldGenHeightfield.h"

/**
 * M3: reading the terrain. Turns the heightfield into the maps that decide biomes.
 * Every map is a FWorldGenHeightfield-shaped float grid with the same size as the terrain
 * ("a heightfield of slopes", "a heightfield of moisture", ...).
 *
 * See docs/study/M3.md for the assignment order, the checkpoints and the hints.
 */
struct WORLDGEN_API FWorldGenAnalysis
{
	/**
	 * TODO(우석) #1
	 * Slope in degrees (0 = flat, 90 = vertical) at every cell.
	 * Height change per meter in X and in Y, then the angle of the combined steepness.
	 * Inside: use the two neighbors (central difference). On the border: the one neighbor you have.
	 */
	static void ComputeSlope(const FWorldGenHeightfield& Height, float MetersPerVertex, FWorldGenHeightfield& OutSlopeDegrees);

	/**
	 * TODO(우석) #2
	 * Flow accumulation: how many cells' worth of rain passes through each cell.
	 * Every cell starts with 1. Visit cells from highest to lowest; each cell gives everything it holds
	 * to its "most downhill" of the 8 neighbors (biggest drop / distance, diagonal distance = sqrt 2).
	 * A cell with no lower neighbor keeps its water (a lake or the map edge).
	 */
	static void ComputeFlow(const FWorldGenHeightfield& Height, FWorldGenHeightfield& OutFlow);

	/**
	 * TODO(우석) #3
	 * Box blur in place: every cell becomes the average of the (2R+1) x (2R+1) square around it.
	 * Near the border, average only the cells that exist. Do it as two passes (X then Y).
	 */
	static void BoxBlur(FWorldGenHeightfield& Field, int32 Radius);

	/** Provided. Flow -> 0..1 wetness: log scale (rivers are thousands of times bigger than hillsides), then blur. */
	static void ComputeMoisture(const FWorldGenHeightfield& Flow, int32 BlurRadius, FWorldGenHeightfield& OutMoisture);

	/** Provided. Air gets colder as you climb: SeaLevelC - LapseRate per 1000 m. */
	static void ComputeTemperature(const FWorldGenHeightfield& Height, float SeaLevelC, float LapseRateCPer1000m,
		FWorldGenHeightfield& OutTemperatureC);
};
