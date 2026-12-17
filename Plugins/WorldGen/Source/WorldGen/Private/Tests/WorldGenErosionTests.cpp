// M2 tests for TODO(우석) #6-#8. Run: Tools > Test Automation > filter "WorldGen.Erosion".

#include "Misc/AutomationTest.h"
#include "WorldGenErosion.h"
#include "WorldGenHeightfield.h"
#include "WorldGenSettings.h"
#include "WorldGenTerrain.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace WorldGenErosionTest
{
	double Total(const FWorldGenHeightfield& F)
	{
		double Sum = 0.0;
		for (const float H : F.Heights) { Sum += H; }
		return Sum;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenThermalTest, "WorldGen.Erosion.6_Thermal",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenThermalTest::RunTest(const FString& Parameters)
{
	// A single 100 m spike on flat ground must slump into a cone no steeper than the talus angle.
	FWorldGenHeightfield Field;
	Field.Init(41, 41, 0.f);
	Field.Set(20, 20, 100.f);
	const double Before = WorldGenErosionTest::Total(Field);

	FWorldGenThermalSettings Settings;
	Settings.Iterations = 3000;
	Settings.TalusAngleDegrees = 45.f;   // max 1 m rise per 1 m cell
	Settings.Strength = 0.5f;
	FWorldGenErosion::ApplyThermal(Field, Settings, 1.f);

	TestTrue(TEXT("The spike came down"), Field.Get(20, 20) < 50.f);
	TestNearlyEqual(TEXT("Total height conserved"), WorldGenErosionTest::Total(Field), Before, Before * 1e-3);

	const float MaxDiff = FMath::Tan(FMath::DegreesToRadians(Settings.TalusAngleDegrees)) * 1.f;
	float Steepest = 0.f;
	for (int32 Y = 0; Y < Field.SizeY; ++Y)
	{
		for (int32 X = 0; X < Field.SizeX; ++X)
		{
			if (X > 0) { Steepest = FMath::Max(Steepest, FMath::Abs(Field.Get(X, Y) - Field.Get(X - 1, Y))); }
			if (Y > 0) { Steepest = FMath::Max(Steepest, FMath::Abs(Field.Get(X, Y) - Field.Get(X, Y - 1))); }
		}
	}
	AddInfo(FString::Printf(TEXT("Steepest 4-neighbor step after thermal: %.3f m (talus %.3f m)"), Steepest, MaxDiff));
	TestTrue(TEXT("No 4-neighbor step steeper than talus (+5%)"), Steepest <= MaxDiff * 1.05f);
	TestTrue(TEXT("Not flattened past the talus angle (steepest step >= 95% of tan(talus)). Did you use tan()?"), Steepest >= MaxDiff * 0.95f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenGradientTest, "WorldGen.Erosion.7_HeightAndGradient",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenGradientTest::RunTest(const FString& Parameters)
{
	// Plane H = 2x + 3y + 10. Bilinear interpolation reproduces a plane exactly.
	FWorldGenHeightfield Field;
	Field.Init(16, 16);
	for (int32 Y = 0; Y < 16; ++Y)
	{
		for (int32 X = 0; X < 16; ++X)
		{
			Field.Set(X, Y, 2.f * X + 3.f * Y + 10.f);
		}
	}

	const FVector2f Points[] = { FVector2f(1.25f, 2.5f), FVector2f(7.9f, 3.1f), FVector2f(13.5f, 13.75f), FVector2f(4.f, 4.f) };
	for (const FVector2f& P : Points)
	{
		float H;
		FVector2f G;
		FWorldGenErosion::HeightAndGradient(Field, P.X, P.Y, H, G);
		TestNearlyEqual(*FString::Printf(TEXT("Height at (%.2f, %.2f)"), P.X, P.Y), H, 2.f * P.X + 3.f * P.Y + 10.f, 1e-3f);
		TestNearlyEqual(*FString::Printf(TEXT("dH/dx at (%.2f, %.2f)"), P.X, P.Y), G.X, 2.f, 1e-3f);
		TestNearlyEqual(*FString::Printf(TEXT("dH/dy at (%.2f, %.2f)"), P.X, P.Y), G.Y, 3.f, 1e-3f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenHydraulicTest, "WorldGen.Erosion.8_Hydraulic",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenHydraulicTest::RunTest(const FString& Parameters)
{
	// Small noise terrain, 1 m per vertex so grid cells and meters match.
	FWorldGenTerrainSettings TerrainSettings;
	TerrainSettings.FeatureSizeMeters = 64.f;
	TerrainSettings.HeightRangeMeters = 30.f;
	TerrainSettings.WarpStrengthMeters = 0.f;

	FWorldGenHeightfield Original;
	FWorldGenTerrain::Generate(TerrainSettings, 99, 129, 1.f, Original);

	FWorldGenHydraulicSettings Settings;
	Settings.NumDroplets = 5000;

	FWorldGenHeightfield A = Original;
	FWorldGenHeightfield B = Original;
	FWorldGenErosion::ApplyHydraulic(A, Settings, 1337);
	FWorldGenErosion::ApplyHydraulic(B, Settings, 1337);

	TestTrue(TEXT("Deterministic: same seed gives identical result"), A.Heights == B.Heights);

	bool bFinite = true;
	double ChangedCells = 0;
	for (int32 i = 0; i < A.Heights.Num(); ++i)
	{
		bFinite &= FMath::IsFinite(A.Heights[i]);
		ChangedCells += FMath::Abs(A.Heights[i] - Original.Heights[i]) > 1e-4f ? 1 : 0;
	}
	TestTrue(TEXT("No NaN or infinity"), bFinite);
	TestTrue(TEXT("Erosion changed at least 10% of the cells"), ChangedCells > A.Heights.Num() * 0.1);

	float OrigMin, OrigMax, NewMin, NewMax;
	Original.GetMinMax(OrigMin, OrigMax);
	A.GetMinMax(NewMin, NewMax);
	AddInfo(FString::Printf(TEXT("Height %.2f..%.2f -> %.2f..%.2f, changed cells %.0f"), OrigMin, OrigMax, NewMin, NewMax, ChangedCells));
	TestTrue(TEXT("Erosion never raises the highest peak"), NewMax <= OrigMax + 0.01f);
	TestTrue(TEXT("Total height does not grow (sediment comes from somewhere)"),
		WorldGenErosionTest::Total(A) <= WorldGenErosionTest::Total(Original) + 1.0);
	return true;
}

#endif
