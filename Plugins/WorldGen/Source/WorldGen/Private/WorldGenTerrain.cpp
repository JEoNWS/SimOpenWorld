#include "WorldGenTerrain.h"
#include "WorldGenHeightfield.h"
#include "WorldGenNoise.h"
#include "WorldGenRandom.h"
#include "WorldGenSettings.h"
#include "Async/ParallelFor.h"

void FWorldGenTerrain::Generate(const FWorldGenTerrainSettings& Settings, int32 WorldSeed, int32 Resolution,
	float MetersPerVertex, FWorldGenHeightfield& Out)
{
	const FWorldGenNoise Noise(FWorldGenRandom::DeriveStageSeed(WorldSeed, EWorldGenStage::Terrain));
	Out.Init(Resolution, Resolution);

	// One task per row. Safe because each row writes only its own cells and Noise is read-only.
	// The result does not depend on thread timing, so it stays deterministic.
	ParallelFor(Resolution, [&](int32 Y)
	{
		for (int32 X = 0; X < Resolution; ++X)
		{
			Out.Set(X, Y, SampleHeight(Noise, Settings, X * MetersPerVertex, Y * MetersPerVertex));
		}
	});
}

float FWorldGenTerrain::SampleHeight(const FWorldGenNoise& Noise, const FWorldGenTerrainSettings& Settings,
	float XMeters, float YMeters)
{
	// TODO(우석) #5
	return Settings.BaseHeightMeters;
}
