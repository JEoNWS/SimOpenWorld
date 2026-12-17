// M2 tests for TODO(우석) #5. Run: Tools > Test Automation > filter "WorldGen.Terrain".

#include "Misc/AutomationTest.h"
#include "WorldGenHeightfield.h"
#include "WorldGenSettings.h"
#include "WorldGenTerrain.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenTerrainTest, "WorldGen.Terrain.5_SampleHeight",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenTerrainTest::RunTest(const FString& Parameters)
{
	FWorldGenTerrainSettings Settings;
	Settings.BaseHeightMeters = -50.f;
	Settings.HeightRangeMeters = 400.f;

	// 257 vertices at 8 m = about 2 km, big enough to cross a few features, small enough to be fast.
	const int32 N = 257;
	const float Spacing = 8.f;

	FWorldGenHeightfield A, B, C;
	FWorldGenTerrain::Generate(Settings, 1337, N, Spacing, A);
	FWorldGenTerrain::Generate(Settings, 1337, N, Spacing, B);
	FWorldGenTerrain::Generate(Settings, 1338, N, Spacing, C);

	TestTrue(TEXT("Same seed gives an identical heightfield"), A.Heights == B.Heights);
	TestFalse(TEXT("Different seed gives a different heightfield"), A.Heights == C.Heights);

	float MinH, MaxH;
	A.GetMinMax(MinH, MaxH);
	AddInfo(FString::Printf(TEXT("Height %.1f .. %.1f m"), MinH, MaxH));
	TestTrue(TEXT("Heights stay in [Base, Base + Range]"),
		MinH >= Settings.BaseHeightMeters - 0.01f && MaxH <= Settings.BaseHeightMeters + Settings.HeightRangeMeters + 0.01f);
	TestTrue(TEXT("Uses at least 10% of the height range (not flat)"), MaxH - MinH > Settings.HeightRangeMeters * 0.1f);

	// Units check: with 2000 m features, neighbors 8 m apart cannot differ by a cliff.
	// If meters are not divided by FeatureSizeMeters, the terrain turns into white noise and this fails.
	float MaxStep = 0.f;
	for (int32 Y = 0; Y < N; ++Y)
	{
		for (int32 X = 1; X < N; ++X)
		{
			MaxStep = FMath::Max(MaxStep, FMath::Abs(A.Get(X, Y) - A.Get(X - 1, Y)));
		}
	}
	AddInfo(FString::Printf(TEXT("Max step between 8 m neighbors: %.2f m"), MaxStep));
	TestTrue(TEXT("Smooth at the feature scale (max neighbor step < 10% of range)"), MaxStep < Settings.HeightRangeMeters * 0.1f);

	// RidgedBlend and warp must actually do something.
	FWorldGenTerrainSettings Soft = Settings;
	Soft.RidgedBlend = 0.f;
	Soft.WarpStrengthMeters = 0.f;
	FWorldGenHeightfield D;
	FWorldGenTerrain::Generate(Soft, 1337, N, Spacing, D);
	TestFalse(TEXT("RidgedBlend / Warp change the result"), A.Heights == D.Heights);

	// The octave settings in the data asset must reach the noise.
	FWorldGenTerrainSettings FewOctaves = Settings;
	FewOctaves.Octaves = 2;
	FWorldGenHeightfield E;
	FWorldGenTerrain::Generate(FewOctaves, 1337, N, Spacing, E);
	TestFalse(TEXT("Settings.Octaves changes the result (Octaves/Lacunarity/Gain are passed to the noise)"), A.Heights == E.Heights);
	return true;
}

#endif
