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

float FWorldGenTerrain::SampleHeight(const FWorldGenNoise& Noise, const FWorldGenTerrainSettings& Settings,	float XMeters, float YMeters)
{
	float X = XMeters / Settings.FeatureSizeMeters;
	float Y = YMeters / Settings.FeatureSizeMeters;
	float warpStrength = Settings.WarpStrengthMeters / Settings.FeatureSizeMeters;
	FWorldGenFBmParams Params;
	Params.Gain = Settings.Gain;
	Params.Lacunarity = Settings.Lacunarity;
	Params.Octaves = Settings.Octaves;
	
	Noise.Warp(X, Y, warpStrength, Params);
	float fbm = Noise.FBm(X, Y, Params);
	float ridged = Noise.Ridged(X, Y, Params);
	
	float clampFbm = fbm / 1.414f + 0.5f;
	float blend = FMath::Lerp(clampFbm, ridged, Settings.RidgedBlend);
	
	float clampBlend = FMath::Clamp(blend, 0.f, 1.f);
	
	return Settings.BaseHeightMeters + clampBlend * Settings.HeightRangeMeters;
}
