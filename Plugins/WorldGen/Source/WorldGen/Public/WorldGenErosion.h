#pragma once

#include "CoreMinimal.h"

struct FWorldGenHeightfield;
struct FWorldGenThermalSettings;
struct FWorldGenHydraulicSettings;

/**
 * Erosion stage. Runs on the heightfield after FWorldGenTerrain.
 * Thermal softens cliffs; hydraulic carves valleys and leaves sediment fans.
 */
struct WORLDGEN_API FWorldGenErosion
{
	/**
	 * TODO(우석) #6
	 * Repeat Iterations times: for each cell, compare with its 4 neighbors.
	 * Where Height - NeighborHeight > MaxDiff (= tan(Talus) * MetersPerVertex), move
	 * Strength * (excess) / 2 from the cell to the neighbor.
	 * Total height must be conserved. Write into a delta buffer, then apply, so the result
	 * does not depend on the loop order.
	 */
	static void ApplyThermal(FWorldGenHeightfield& Field, const FWorldGenThermalSettings& Settings, float MetersPerVertex);

	/**
	 * TODO(우석) #7
	 * Bilinear height and gradient (dH/dx, dH/dy per grid cell) at a fractional position.
	 * On a plane H = a*x + b*y it must return exactly that height and gradient (a, b).
	 */
	static void HeightAndGradient(const FWorldGenHeightfield& Field, float X, float Y, float& OutHeight, FVector2f& OutGradient);

	/**
	 * TODO(우석) #8
	 * Droplet erosion. For each droplet: random start (seeded by the Erosion stage), then up to
	 * MaxLifetime steps of: gradient -> direction (with inertia) -> move 1 cell -> height delta ->
	 * capacity = max(-delta * speed * water * CapacityFactor, MinCapacity) -> erode or deposit ->
	 * speed and evaporation update. See docs/study/M2.md for the full step list.
	 * Run droplets one after another (no ParallelFor) so the result is deterministic.
	 */
	static void ApplyHydraulic(FWorldGenHeightfield& Field, const FWorldGenHydraulicSettings& Settings, int32 WorldSeed);
};
