#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"

/**
 * Pipeline stages. Each stage gets its own seed derived from the world seed,
 * so retuning one stage (e.g. scatter) never changes the output of another (e.g. terrain).
 * Append new stages at the end; the stage name, not the enum value, feeds the hash.
 */
enum class EWorldGenStage : uint8
{
	Terrain,
	Erosion,
	Biome,
	Scatter,
	Roads,
	Landmarks,
};

/**
 * Deterministic seed derivation.
 *
 * Uses SplitMix64 and CRC32 of fixed stage names instead of GetTypeHash(FName),
 * because FName hashes are not stable between editor sessions. The same world seed
 * must produce the same world on every machine and every engine run.
 */
struct WORLDGEN_API FWorldGenRandom
{
	/** One SplitMix64 step: a cheap, well-distributed 64-bit mix. */
	static uint64 Mix64(uint64 Value);

	static const TCHAR* GetStageName(EWorldGenStage Stage);

	/** Seed for a whole stage. */
	static int32 DeriveStageSeed(int32 WorldSeed, EWorldGenStage Stage);

	/** Seed for one World Partition cell (or any grid cell) inside a stage. Order of generation does not matter. */
	static int32 DeriveCellSeed(int32 StageSeed, const FIntPoint& Cell);

	static FRandomStream MakeStream(int32 WorldSeed, EWorldGenStage Stage);
	static FRandomStream MakeCellStream(int32 WorldSeed, EWorldGenStage Stage, const FIntPoint& Cell);
};
