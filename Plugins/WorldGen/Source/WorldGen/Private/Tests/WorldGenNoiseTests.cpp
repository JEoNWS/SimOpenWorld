// M2 tests for TODO(우석) #1-#4. They fail until the noise functions are written.
// Run: Tools > Test Automation > filter "WorldGen.Noise".

#include "Misc/AutomationTest.h"
#include "WorldGenNoise.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace WorldGenNoiseTest
{
	// Deterministic sample positions spread over many lattice cells, including negative ones.
	FVector2f SamplePos(int32 i)
	{
		return FVector2f(FMath::Fmod(i * 0.6180339f, 64.f) - 32.f, FMath::Fmod(i * 0.4142135f, 64.f) - 32.f);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenNoisePerlinTest, "WorldGen.Noise.1_Perlin",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenNoisePerlinTest::RunTest(const FString& Parameters)
{
	using namespace WorldGenNoiseTest;
	const FWorldGenNoise Noise(1337);
	const FWorldGenNoise Same(1337);
	const FWorldGenNoise Other(42);

	// Zero on the lattice: every corner's offset vector is (0,0).
	for (int32 i = -5; i <= 5; ++i)
	{
		TestNearlyEqual(*FString::Printf(TEXT("Zero at lattice point (%d, %d)"), i, i * 2), Noise.Perlin(i, i * 2), 0.f, 1e-5f);
	}

	double Sum = 0.0, SumSq = 0.0;
	float MinV = 1e9f, MaxV = -1e9f;
	int32 DifferentFromOtherSeed = 0;
	const int32 Count = 20000;
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector2f P = SamplePos(i);
		const float V = Noise.Perlin(P.X, P.Y);
		if (V != Same.Perlin(P.X, P.Y))
		{
			AddError(TEXT("Same seed must give the same value"));
			return false;
		}
		if (FMath::Abs(V - Other.Perlin(P.X, P.Y)) > 1e-3f)
		{
			++DifferentFromOtherSeed;
		}
		MinV = FMath::Min(MinV, V);
		MaxV = FMath::Max(MaxV, V);
		Sum += V;
		SumSq += V * V;

		// Continuity: a tiny step must give a tiny change.
		const float Step = Noise.Perlin(P.X + 1e-3f, P.Y + 1e-3f);
		if (FMath::Abs(Step - V) > 0.01f)
		{
			AddError(FString::Printf(TEXT("Not continuous near (%.3f, %.3f): %.4f -> %.4f"), P.X, P.Y, V, Step));
			return false;
		}
	}

	const double Mean = Sum / Count;
	const double StdDev = FMath::Sqrt(FMath::Max(0.0, SumSq / Count - Mean * Mean));
	AddInfo(FString::Printf(TEXT("Perlin min %.3f max %.3f mean %.3f stddev %.3f"), MinV, MaxV, Mean, StdDev));

	TestTrue(TEXT("Range within [-1, 1]"), MinV >= -1.f && MaxV <= 1.f);
	TestTrue(TEXT("Uses the range (stddev > 0.1). A stub returning 0 fails here."), StdDev > 0.1);
	TestTrue(TEXT("Mean near 0"), FMath::Abs(Mean) < 0.05);
	TestTrue(TEXT("Different seed gives different noise"), DifferentFromOtherSeed > Count / 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenNoiseFBmTest, "WorldGen.Noise.2_FBm",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenNoiseFBmTest::RunTest(const FString& Parameters)
{
	using namespace WorldGenNoiseTest;
	const FWorldGenNoise Noise(7);

	FWorldGenFBmParams One;
	One.Octaves = 1;
	FWorldGenFBmParams Six;
	Six.Octaves = 6;

	bool bOctave1MatchesPerlin = true;
	float MinV = 1e9f, MaxV = -1e9f;
	double DiffFromPerlin = 0.0;
	for (int32 i = 0; i < 5000; ++i)
	{
		const FVector2f P = SamplePos(i);
		const float Base = Noise.Perlin(P.X, P.Y);
		bOctave1MatchesPerlin &= FMath::IsNearlyEqual(Noise.FBm(P.X, P.Y, One), Base, 1e-5f);
		const float V = Noise.FBm(P.X, P.Y, Six);
		MinV = FMath::Min(MinV, V);
		MaxV = FMath::Max(MaxV, V);
		DiffFromPerlin += FMath::Abs(V - Base);
	}

	TestTrue(TEXT("Octaves = 1 equals Perlin"), bOctave1MatchesPerlin);
	TestTrue(TEXT("Normalized: stays within [-1, 1]"), MinV >= -1.f && MaxV <= 1.f);
	TestTrue(TEXT("Not flat"), MaxV - MinV > 0.3f);
	TestTrue(TEXT("6 octaves adds detail (differs from 1 octave)"), DiffFromPerlin / 5000.0 > 0.01);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenNoiseRidgedTest, "WorldGen.Noise.3_Ridged",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenNoiseRidgedTest::RunTest(const FString& Parameters)
{
	using namespace WorldGenNoiseTest;
	const FWorldGenNoise Noise(7);
	const FWorldGenFBmParams Params;

	float MinV = 1e9f, MaxV = -1e9f;
	for (int32 i = 0; i < 5000; ++i)
	{
		const FVector2f P = SamplePos(i);
		const float V = Noise.Ridged(P.X, P.Y, Params);
		MinV = FMath::Min(MinV, V);
		MaxV = FMath::Max(MaxV, V);
	}
	AddInfo(FString::Printf(TEXT("Ridged min %.3f max %.3f"), MinV, MaxV));

	TestTrue(TEXT("Range within [0, 1]"), MinV >= 0.f && MaxV <= 1.0001f);
	TestTrue(TEXT("Not flat"), MaxV - MinV > 0.3f);

	// Ridge top: Perlin is 0 on lattice points, so (1 - |0|)^2 = 1 there.
	TestTrue(TEXT("High near a lattice point (ridge top)"), Noise.Ridged(3.f, 5.f, Params) > 0.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenNoiseWarpTest, "WorldGen.Noise.4_Warp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenNoiseWarpTest::RunTest(const FString& Parameters)
{
	using namespace WorldGenNoiseTest;
	const FWorldGenNoise Noise(7);
	const FWorldGenFBmParams Params;

	float X = 3.3f, Y = -1.7f;
	Noise.Warp(X, Y, 0.f, Params);
	TestTrue(TEXT("Strength 0 leaves the point unchanged"), X == 3.3f && Y == -1.7f);

	int32 Moved = 0;
	float MaxMove = 0.f;
	for (int32 i = 0; i < 2000; ++i)
	{
		const FVector2f P = SamplePos(i);
		float AX = P.X, AY = P.Y, BX = P.X, BY = P.Y;
		Noise.Warp(AX, AY, 2.f, Params);
		Noise.Warp(BX, BY, 2.f, Params);
		if (AX != BX || AY != BY)
		{
			AddError(TEXT("Warp must be deterministic"));
			return false;
		}
		const float Move = FVector2f(AX - P.X, AY - P.Y).Size();
		MaxMove = FMath::Max(MaxMove, Move);
		Moved += Move > 0.05f ? 1 : 0;
	}

	// Both offsets must be sampled at the ORIGINAL position. Updating X first and then using it for Y
	// couples the two axes and skews the warp diagonally.
	{
		const float OX = 4.4f, OY = 2.2f, S = 1.5f;
		float WX = OX, WY = OY;
		Noise.Warp(WX, WY, S, Params);
		TestNearlyEqual(TEXT("Warp X uses FBm at the original (X + 5.2, Y + 1.3)"), WX, OX + S * Noise.FBm(OX + 5.2f, OY + 1.3f, Params), 1e-5f);
		TestNearlyEqual(TEXT("Warp Y uses FBm at the original (X + 1.7, Y + 9.2)"), WY, OY + S * Noise.FBm(OX + 1.7f, OY + 9.2f, Params), 1e-5f);
	}

	TestTrue(TEXT("Strength 2 moves most points"), Moved > 1000);
	TestTrue(TEXT("Move is bounded by about Strength * sqrt(2)"), MaxMove <= 2.f * 1.4143f);
	return true;
}

#endif
