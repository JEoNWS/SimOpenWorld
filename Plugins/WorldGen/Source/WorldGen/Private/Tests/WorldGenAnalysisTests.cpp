// M3 tests for TODO(우석) #1-#3. Run: Tools > Test Automation > filter "WorldGen.Analysis".

#include "Misc/AutomationTest.h"
#include "WorldGenAnalysis.h"
#include "WorldGenHeightfield.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenSlopeTest, "WorldGen.Analysis.1_Slope",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenSlopeTest::RunTest(const FString& Parameters)
{
	const int32 N = 12;
	FWorldGenHeightfield Field, Slope;

	// Flat ground -> 0 degrees everywhere.
	Field.Init(N, N, 50.f);
	FWorldGenAnalysis::ComputeSlope(Field, 1.f, Slope);
	float MinS, MaxS;
	Slope.GetMinMax(MinS, MaxS);
	TestNearlyEqual(TEXT("Flat ground is 0 deg"), MaxS, 0.f, 1e-3f);

	// Ramp rising 1 m per 1 m in X -> 45 degrees, also on the border cells.
	for (int32 Y = 0; Y < N; ++Y)
	{
		for (int32 X = 0; X < N; ++X)
		{
			Field.Set(X, Y, static_cast<float>(X));
		}
	}
	FWorldGenAnalysis::ComputeSlope(Field, 1.f, Slope);
	TestNearlyEqual(TEXT("1:1 ramp is 45 deg (inside)"), Slope.Get(5, 5), 45.f, 0.01f);
	TestNearlyEqual(TEXT("1:1 ramp is 45 deg (left border)"), Slope.Get(0, 3), 45.f, 0.01f);
	TestNearlyEqual(TEXT("1:1 ramp is 45 deg (right border)"), Slope.Get(N - 1, 3), 45.f, 0.01f);
	TestNearlyEqual(TEXT("1:1 ramp is 45 deg (top border, slope is along X)"), Slope.Get(4, 0), 45.f, 0.01f);

	// Same heights but vertices 2 m apart -> half as steep: atan(0.5) = 26.57 deg.
	FWorldGenAnalysis::ComputeSlope(Field, 2.f, Slope);
	TestNearlyEqual(TEXT("MetersPerVertex is used (2 m spacing -> 26.57 deg)"), Slope.Get(5, 5), 26.565f, 0.01f);

	// Diagonal ramp: 1 m per m in X AND in Y -> steepness sqrt(2) -> 54.74 deg.
	for (int32 Y = 0; Y < N; ++Y)
	{
		for (int32 X = 0; X < N; ++X)
		{
			Field.Set(X, Y, static_cast<float>(X + Y));
		}
	}
	FWorldGenAnalysis::ComputeSlope(Field, 1.f, Slope);
	TestNearlyEqual(TEXT("X and Y combine: diagonal ramp is 54.74 deg"), Slope.Get(6, 6), 54.7356f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenFlowTest, "WorldGen.Analysis.2_Flow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenFlowTest::RunTest(const FString& Parameters)
{
	// Ramp going down in +X. Straight right is the steepest way (diagonals drop the same but are sqrt 2 farther).
	// So every row is its own little river: cell X collects the rain of cells 0..X -> flow = X + 1.
	const int32 N = 10;
	FWorldGenHeightfield Field, Flow;
	Field.Init(N, N);
	for (int32 Y = 0; Y < N; ++Y)
	{
		for (int32 X = 0; X < N; ++X)
		{
			Field.Set(X, Y, 100.f - X);
		}
	}
	FWorldGenAnalysis::ComputeFlow(Field, Flow);

	bool bRowsOk = true;
	for (int32 Y = 0; Y < N && bRowsOk; ++Y)
	{
		for (int32 X = 0; X < N; ++X)
		{
			if (!FMath::IsNearlyEqual(Flow.Get(X, Y), static_cast<float>(X + 1)))
			{
				AddError(FString::Printf(TEXT("Ramp: flow at (%d, %d) is %.1f, expected %d"), X, Y, Flow.Get(X, Y), X + 1));
				bRowsOk = false;
				break;
			}
		}
	}

	// Bowl: all rain on the map must end up in the single lowest cell.
	const int32 B = 17;
	Field.Init(B, B);
	for (int32 Y = 0; Y < B; ++Y)
	{
		for (int32 X = 0; X < B; ++X)
		{
			Field.Set(X, Y, static_cast<float>((X - 8) * (X - 8) + (Y - 8) * (Y - 8)));
		}
	}
	FWorldGenAnalysis::ComputeFlow(Field, Flow);
	TestNearlyEqual(TEXT("Bowl: the bottom collects all 289 cells of rain"), Flow.Get(8, 8), 289.f, 0.01f);
	TestNearlyEqual(TEXT("Bowl: a rim corner only has its own rain"), Flow.Get(0, 0), 1.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenBlurTest, "WorldGen.Analysis.3_BoxBlur",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenBlurTest::RunTest(const FString& Parameters)
{
	FWorldGenHeightfield Field;

	// A constant map stays the same, border included.
	Field.Init(9, 7, 3.f);
	FWorldGenAnalysis::BoxBlur(Field, 2);
	float MinV, MaxV;
	Field.GetMinMax(MinV, MaxV);
	TestTrue(TEXT("Constant map is unchanged (also at the border)"), FMath::IsNearlyEqual(MinV, 3.f, 1e-4f) && FMath::IsNearlyEqual(MaxV, 3.f, 1e-4f));

	// One bright pixel in the middle spreads into a 5x5 square of 1/25 each.
	Field.Init(21, 21, 0.f);
	Field.Set(10, 10, 25.f);
	FWorldGenAnalysis::BoxBlur(Field, 2);
	TestNearlyEqual(TEXT("Spike center becomes 25 / 25 = 1"), Field.Get(10, 10), 1.f, 1e-4f);
	TestNearlyEqual(TEXT("Spike reaches 2 cells away"), Field.Get(12, 8), 1.f, 1e-4f);
	TestNearlyEqual(TEXT("Spike does not reach 3 cells away"), Field.Get(13, 10), 0.f, 1e-4f);

	double Sum = 0.0;
	for (const float V : Field.Heights) { Sum += V; }
	TestNearlyEqual(TEXT("Away from the border nothing is lost (sum stays 25)"), Sum, 25.0, 1e-3);

	// Radius 0 does nothing.
	Field.Init(5, 5, 0.f);
	Field.Set(2, 2, 7.f);
	FWorldGenAnalysis::BoxBlur(Field, 0);
	TestNearlyEqual(TEXT("Radius 0 leaves the map as is"), Field.Get(2, 2), 7.f, 1e-5f);
	return true;
}

#endif
