#pragma once

#include "CoreMinimal.h"
#include "WorldGenScatterSet.h"

struct FWorldGenHeightfield;
struct FWorldGenBiomeRule;

/**
 * M4: the rules that turn a PCG sample point into "a tree here, this big, turned this way" (or nothing).
 *
 * Pure functions on plain data, like M2 and M3: no level, no PCG, so the tests can check them directly.
 * The PCG nodes in Private/WorldGenPCGNodes.cpp only glue these to PCG points.
 *
 * See docs/study/M4.md for the assignment order, the checkpoints and the hints.
 */
struct WORLDGEN_API FWorldGenScatter
{
	/**
	 * TODO(우석) #1
	 * World position (Unreal units, cm) -> the nearest grid cell.
	 * Cell (0,0) sits exactly at GridOriginCm; neighboring cells are MetersPerVertex meters apart.
	 * Returns false (and leaves OutCell alone) when the nearest cell is outside 0..Size-1.
	 * Only X and Y matter; Z is ignored.
	 */
	static bool WorldToCell(const FVector& WorldPosCm, const FVector& GridOriginCm, float MetersPerVertex,
		int32 SizeX, int32 SizeY, FIntPoint& OutCell);

	/**
	 * TODO(우석) #2
	 * A dice roll in [0, 1) that depends only on (Seed, position, Salt), never on the order points are visited.
	 * Round X and Y to whole centimeters first, so the same spot always gives the same roll.
	 * Different Salt = an independent roll for the same point (0: which mesh, 1: yaw, 2: scale, ...).
	 * Use FWorldGenRandom::Mix64.
	 */
	static float Random01(int32 Seed, const FVector& WorldPosCm, uint32 Salt);

	/**
	 * TODO(우석) #3
	 * "How deep inside the biome is this cell", 0..1, for a soft edge.
	 * 1) Mask: 1 where BiomeMap == Biome, else 0.
	 * 2) Blur the mask with FWorldGenAnalysis::BoxBlur (M3) and RadiusCells.
	 * 3) Stretch: a cell right on the border has about 0.5 after the blur. Map 0.5 -> 0 and 1 -> 1 (clamped to 0..1),
	 *    so density really fades to zero at the edge.
	 * RadiusCells 0: the mask as it is (hard edge).
	 */
	static void ComputeBiomeWeight(const TArray<uint8>& BiomeMap, int32 SizeX, int32 SizeY, uint8 Biome, int32 RadiusCells,
		FWorldGenHeightfield& OutWeight);

	/**
	 * TODO(우석) #4
	 * Roulette: which entry (if any) this point becomes.
	 * Candidates: entries whose biome (EntryBiomes[i]) is Biome and whose SlopeRange contains SlopeDeg.
	 * Lay the candidates' Density end to end on a 0..1 ruler, in entry order. If they add up to more than 1,
	 * shrink them all by the same factor so they fit exactly. Then multiply every slice by DensityScale (edge fade).
	 * Return the index of the slice Roll falls into, or INDEX_NONE if Roll lands past the last slice.
	 */
	static int32 PickEntry(const TArray<FWorldGenScatterEntry>& Entries, const TArray<int32>& EntryBiomes,
		int32 Biome, float SlopeDeg, float DensityScale, float Roll);

	/**
	 * TODO(우석) #5
	 * Where and how the mesh stands.
	 * - Location: unchanged.
	 * - Scale: uniform, Lerp(ScaleRange.Min, ScaleRange.Max, RollScale).
	 * - Up axis: (0,0,1) blended toward SurfaceNormal by AlignToNormal, normalized.
	 * - Yaw: RollYaw * 360 degrees around the mesh's own up axis (turn first, then tilt).
	 */
	static FTransform MakeTransform(const FVector& LocationCm, const FVector& SurfaceNormal, const FWorldGenScatterEntry& Entry,
		float RollYaw, float RollScale);

	/** Provided. Entry.Biome (a name) -> index into the biome rules, INDEX_NONE if no biome has that name. */
	static TArray<int32> ResolveBiomeIndices(const TArray<FWorldGenScatterEntry>& Entries, const TArray<FWorldGenBiomeRule>& Biomes);

	/** Provided. Unit surface normal at a cell, from the height differences to the neighbors (like the slope in M3). */
	static FVector NormalAt(const FWorldGenHeightfield& Height, int32 X, int32 Y, float MetersPerVertex);
};
