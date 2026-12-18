// M4 tests for TODO(우석) #1-#5. Run: Tools > Test Automation > filter "WorldGen.Scatter".

#include "Misc/AutomationTest.h"
#include "WorldGenScatter.h"
#include "WorldGenHeightfield.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenScatterWorldToCellTest, "WorldGen.Scatter.1_WorldToCell",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenScatterWorldToCellTest::RunTest(const FString& Parameters)
{
	// 10 x 8 cells, 2 m (200 uu) apart, grid starts at (1000, -500).
	const FVector Origin(1000.f, -500.f, 300.f);
	const float Mpv = 2.f;
	const int32 SX = 10, SY = 8;
	FIntPoint Cell(-7, -7);

	TestTrue(TEXT("Origin is inside"), FWorldGenScatter::WorldToCell(Origin, Origin, Mpv, SX, SY, Cell));
	TestTrue(TEXT("Origin -> (0,0)"), Cell == FIntPoint(0, 0));

	TestTrue(TEXT("Inside"), FWorldGenScatter::WorldToCell(Origin + FVector(450.f, 210.f, 9999.f), Origin, Mpv, SX, SY, Cell));
	TestTrue(TEXT("(4.5 m, 2.1 m) / 2 m -> (2.25, 1.05) -> nearest (2,1); Z is ignored"), Cell == FIntPoint(2, 1));

	FWorldGenScatter::WorldToCell(Origin + FVector(499.f, 0.f, 0.f), Origin, Mpv, SX, SY, Cell);
	TestEqual(TEXT("2.495 cells rounds down to 2"), Cell.X, 2);
	FWorldGenScatter::WorldToCell(Origin + FVector(501.f, 0.f, 0.f), Origin, Mpv, SX, SY, Cell);
	TestEqual(TEXT("2.505 cells rounds up to 3 (nearest, not floor)"), Cell.X, 3);

	TestTrue(TEXT("Slightly left of the origin is still nearest to cell 0"),
		FWorldGenScatter::WorldToCell(Origin + FVector(-90.f, 0.f, 0.f), Origin, Mpv, SX, SY, Cell));
	TestEqual(TEXT("-0.45 cells -> 0"), Cell.X, 0);

	Cell = FIntPoint(-7, -7);
	TestFalse(TEXT("-0.55 cells is outside"), FWorldGenScatter::WorldToCell(Origin + FVector(-110.f, 0.f, 0.f), Origin, Mpv, SX, SY, Cell));
	TestTrue(TEXT("OutCell untouched when outside"), Cell == FIntPoint(-7, -7));

	TestTrue(TEXT("Last cell"), FWorldGenScatter::WorldToCell(Origin + FVector(9 * 200.f + 99.f, 7 * 200.f, 0.f), Origin, Mpv, SX, SY, Cell));
	TestTrue(TEXT("Last cell -> (9,7)"), Cell == FIntPoint(9, 7));
	TestFalse(TEXT("Past the last X"), FWorldGenScatter::WorldToCell(Origin + FVector(9 * 200.f + 101.f, 0.f, 0.f), Origin, Mpv, SX, SY, Cell));
	TestFalse(TEXT("Past the last Y"), FWorldGenScatter::WorldToCell(Origin + FVector(0.f, 7 * 200.f + 101.f, 0.f), Origin, Mpv, SX, SY, Cell));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenScatterRandomTest, "WorldGen.Scatter.2_Random01",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenScatterRandomTest::RunTest(const FString& Parameters)
{
	const FVector P(12345.f, -6789.f, 50.f);

	TestEqual(TEXT("Same input -> same roll"), FWorldGenScatter::Random01(1337, P, 0), FWorldGenScatter::Random01(1337, P, 0));
	TestEqual(TEXT("Z is ignored"), FWorldGenScatter::Random01(1337, P, 0), FWorldGenScatter::Random01(1337, P + FVector(0.f, 0.f, 500.f), 0));
	TestEqual(TEXT("Sub-centimeter jitter is rounded away"),
		FWorldGenScatter::Random01(1337, FVector(100.2f, 50.4f, 0.f), 0), FWorldGenScatter::Random01(1337, FVector(99.8f, 49.6f, 0.f), 0));
	TestTrue(TEXT("1 cm apart -> different roll"),
		FWorldGenScatter::Random01(1337, FVector(100.f, 50.f, 0.f), 0) != FWorldGenScatter::Random01(1337, FVector(101.f, 50.f, 0.f), 0));
	TestTrue(TEXT("X and Y are not interchangeable"),
		FWorldGenScatter::Random01(1337, FVector(300.f, 700.f, 0.f), 0) != FWorldGenScatter::Random01(1337, FVector(700.f, 300.f, 0.f), 0));
	TestTrue(TEXT("Different salt -> different roll"), FWorldGenScatter::Random01(1337, P, 0) != FWorldGenScatter::Random01(1337, P, 1));
	TestTrue(TEXT("Different seed -> different roll"), FWorldGenScatter::Random01(1337, P, 0) != FWorldGenScatter::Random01(1338, P, 0));

	// 10,000 points on a grid: every roll in [0,1), and spread evenly over 10 buckets.
	int32 Buckets[10] = {};
	double Sum = 0.0;
	bool bAllInRange = true;
	for (int32 Y = 0; Y < 100; ++Y)
	{
		for (int32 X = 0; X < 100; ++X)
		{
			const float R = FWorldGenScatter::Random01(1337, FVector(X * 137.f, Y * 251.f, 0.f), 0);
			bAllInRange &= (R >= 0.f && R < 1.f);
			Sum += R;
			++Buckets[FMath::Clamp(static_cast<int32>(R * 10.f), 0, 9)];
		}
	}
	TestTrue(TEXT("Every roll is in [0, 1)"), bAllInRange);
	TestTrue(FString::Printf(TEXT("Mean is about 0.5 (got %.3f)"), Sum / 10000.0), FMath::Abs(Sum / 10000.0 - 0.5) < 0.02);
	for (int32 B = 0; B < 10; ++B)
	{
		TestTrue(FString::Printf(TEXT("Bucket %d has about 1000 rolls (got %d)"), B, Buckets[B]), Buckets[B] > 850 && Buckets[B] < 1150);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenScatterPickTest, "WorldGen.Scatter.4_PickEntry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenScatterPickTest::RunTest(const FString& Parameters)
{
	TArray<FWorldGenScatterEntry> E;
	E.AddDefaulted(5);
	E[0].Name = TEXT("Tree");      E[0].Density = 0.5f; E[0].SlopeRange = FFloatInterval(0.f, 30.f);
	E[1].Name = TEXT("Bush");      E[1].Density = 0.2f; E[1].SlopeRange = FFloatInterval(0.f, 30.f);
	E[2].Name = TEXT("Rock");      E[2].Density = 0.3f; E[2].SlopeRange = FFloatInterval(0.f, 90.f);
	E[3].Name = TEXT("SteepBush"); E[3].Density = 0.1f; E[3].SlopeRange = FFloatInterval(31.f, 90.f);
	E[4].Name = TEXT("Unknown");   E[4].Density = 1.0f;                         // biome name did not resolve
	const TArray<int32> B = { 1, 1, 2, 1, INDEX_NONE };

	// Biome 1, gentle slope: [0, 0.5) Tree, [0.5, 0.7) Bush, beyond: nothing.
	TestEqual(TEXT("Roll 0.10 -> Tree"), FWorldGenScatter::PickEntry(E, B, 1, 10.f, 1.f, 0.10f), 0);
	TestEqual(TEXT("Roll 0.49 -> Tree"), FWorldGenScatter::PickEntry(E, B, 1, 10.f, 1.f, 0.49f), 0);
	TestEqual(TEXT("Roll 0.55 -> Bush"), FWorldGenScatter::PickEntry(E, B, 1, 10.f, 1.f, 0.55f), 1);
	TestEqual(TEXT("Roll 0.69 -> Bush"), FWorldGenScatter::PickEntry(E, B, 1, 10.f, 1.f, 0.69f), 1);
	TestEqual(TEXT("Roll 0.71 -> nothing"), FWorldGenScatter::PickEntry(E, B, 1, 10.f, 1.f, 0.71f), static_cast<int32>(INDEX_NONE));

	// Steep ground: Tree and Bush drop out, SteepBush is the only slice [0, 0.1).
	TestEqual(TEXT("Steep, roll 0.05 -> SteepBush"), FWorldGenScatter::PickEntry(E, B, 1, 40.f, 1.f, 0.05f), 3);
	TestEqual(TEXT("Steep, roll 0.15 -> nothing"), FWorldGenScatter::PickEntry(E, B, 1, 40.f, 1.f, 0.15f), static_cast<int32>(INDEX_NONE));

	// Other biomes.
	TestEqual(TEXT("Biome 2 -> Rock"), FWorldGenScatter::PickEntry(E, B, 2, 10.f, 1.f, 0.2f), 2);
	TestEqual(TEXT("Biome 0 has no entries -> nothing (the unresolved entry never matches)"),
		FWorldGenScatter::PickEntry(E, B, 0, 10.f, 1.f, 0.0f), static_cast<int32>(INDEX_NONE));

	// Edge fade halves every slice: [0, 0.25) Tree, [0.25, 0.35) Bush.
	TestEqual(TEXT("Scale 0.5, roll 0.20 -> Tree"), FWorldGenScatter::PickEntry(E, B, 1, 10.f, 0.5f, 0.20f), 0);
	TestEqual(TEXT("Scale 0.5, roll 0.30 -> Bush"), FWorldGenScatter::PickEntry(E, B, 1, 10.f, 0.5f, 0.30f), 1);
	TestEqual(TEXT("Scale 0.5, roll 0.36 -> nothing"), FWorldGenScatter::PickEntry(E, B, 1, 10.f, 0.5f, 0.36f), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("Scale 0 -> nothing even for roll 0"), FWorldGenScatter::PickEntry(E, B, 1, 10.f, 0.f, 0.f), static_cast<int32>(INDEX_NONE));

	// Over-full: 0.9 + 0.6 = 1.5 -> shrink by 1/1.5 -> [0, 0.6) Tree, [0.6, 1.0) Bush. Nothing is ever empty.
	E[0].Density = 0.9f;
	E[1].Density = 0.6f;
	TestEqual(TEXT("Over-full, roll 0.59 -> Tree"), FWorldGenScatter::PickEntry(E, B, 1, 10.f, 1.f, 0.59f), 0);
	TestEqual(TEXT("Over-full, roll 0.61 -> Bush"), FWorldGenScatter::PickEntry(E, B, 1, 10.f, 1.f, 0.61f), 1);
	TestEqual(TEXT("Over-full, roll 0.99 -> Bush"), FWorldGenScatter::PickEntry(E, B, 1, 10.f, 1.f, 0.99f), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenScatterWeightTest, "WorldGen.Scatter.3_BiomeWeight",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenScatterWeightTest::RunTest(const FString& Parameters)
{
	// 20 x 5 map. Columns 0..9 are biome 1, columns 10..19 are biome 0. Every row is the same.
	const int32 SX = 20, SY = 5;
	TArray<uint8> Map;
	Map.SetNumZeroed(SX * SY);
	for (int32 Y = 0; Y < SY; ++Y)
	{
		for (int32 X = 0; X < 10; ++X)
		{
			Map[Y * SX + X] = 1;
		}
	}

	FWorldGenHeightfield W;
	FWorldGenScatter::ComputeBiomeWeight(Map, SX, SY, 1, 2, W);
	if (!TestTrue(TEXT("Output has the map's size"), W.SizeX == SX && W.SizeY == SY && W.Heights.Num() == SX * SY))
	{
		return false;
	}

	// Radius 2: blurred value = biome-1 cells in [x-2, x+2] / cells that exist. Then 0.5 -> 0, 1 -> 1.
	TestNearlyEqual(TEXT("Deep inside (x=5) -> 1"), W.Get(5, 2), 1.f, 1e-4f);
	TestNearlyEqual(TEXT("x=7: blur 5/5 -> 1"), W.Get(7, 2), 1.f, 1e-4f);
	TestNearlyEqual(TEXT("x=8: blur 4/5 = 0.8 -> 0.6"), W.Get(8, 2), 0.6f, 1e-4f);
	TestNearlyEqual(TEXT("x=9 (last cell inside): blur 3/5 = 0.6 -> 0.2"), W.Get(9, 2), 0.2f, 1e-4f);
	TestNearlyEqual(TEXT("x=10 (first cell outside): blur 0.4 -> clamped to 0"), W.Get(10, 2), 0.f, 1e-4f);
	TestNearlyEqual(TEXT("Map edge (x=0) does not fade: blur 3/3 -> 1"), W.Get(0, 0), 1.f, 1e-4f);
	TestNearlyEqual(TEXT("Same in every row (top row)"), W.Get(9, 0), 0.2f, 1e-4f);

	// The other biome sees the mirror image.
	FWorldGenScatter::ComputeBiomeWeight(Map, SX, SY, 0, 2, W);
	TestNearlyEqual(TEXT("Biome 0 at x=10: 3/5 -> 0.2"), W.Get(10, 2), 0.2f, 1e-4f);
	TestNearlyEqual(TEXT("Biome 0 at x=9: 0"), W.Get(9, 2), 0.f, 1e-4f);

	// Radius 0: a hard edge, just the mask.
	FWorldGenScatter::ComputeBiomeWeight(Map, SX, SY, 1, 0, W);
	TestNearlyEqual(TEXT("Radius 0, x=9 -> 1"), W.Get(9, 2), 1.f, 1e-4f);
	TestNearlyEqual(TEXT("Radius 0, x=10 -> 0"), W.Get(10, 2), 0.f, 1e-4f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenScatterTransformTest, "WorldGen.Scatter.5_Transform",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenScatterTransformTest::RunTest(const FString& Parameters)
{
	FWorldGenScatterEntry Entry;
	Entry.ScaleRange = FFloatInterval(2.f, 4.f);
	Entry.AlignToNormal = 0.f;

	const FVector Loc(100.f, 200.f, 300.f);
	const FVector Normal = FVector(1.f, 0.f, 1.f).GetSafeNormal();   // ground tilted 45 deg

	FTransform T = FWorldGenScatter::MakeTransform(Loc, Normal, Entry, 0.f, 0.5f);
	TestTrue(TEXT("Location unchanged"), T.GetLocation().Equals(Loc, 0.01f));
	TestTrue(TEXT("RollScale 0.5 -> uniform scale 3"), T.GetScale3D().Equals(FVector(3.f), 1e-3f));
	TestTrue(TEXT("RollScale 0 -> Min"), FWorldGenScatter::MakeTransform(Loc, Normal, Entry, 0.f, 0.f).GetScale3D().Equals(FVector(2.f), 1e-3f));
	TestTrue(TEXT("RollScale 1 -> Max"), FWorldGenScatter::MakeTransform(Loc, Normal, Entry, 0.f, 1.f).GetScale3D().Equals(FVector(4.f), 1e-3f));

	// Align 0: stands straight up whatever the ground does.
	TestTrue(TEXT("Align 0 -> up axis is +Z"), T.GetUnitAxis(EAxis::Z).Equals(FVector::UpVector, 1e-3f));

	// Yaw: a quarter turn around +Z points the mesh's X axis at +Y.
	T = FWorldGenScatter::MakeTransform(Loc, Normal, Entry, 0.25f, 0.f);
	TestTrue(TEXT("RollYaw 0.25 -> X axis points to +Y"), T.GetUnitAxis(EAxis::X).Equals(FVector(0.f, 1.f, 0.f), 1e-3f));

	// Align 1: up axis is the ground normal, for any yaw (turn first, then tilt).
	Entry.AlignToNormal = 1.f;
	T = FWorldGenScatter::MakeTransform(Loc, Normal, Entry, 0.37f, 0.f);
	TestTrue(TEXT("Align 1 -> up axis is the normal (with yaw 0.37)"), T.GetUnitAxis(EAxis::Z).Equals(Normal, 1e-3f));

	// Align 0.5: halfway between +Z and a 45 deg normal = 22.5 deg tilt.
	Entry.AlignToNormal = 0.5f;
	T = FWorldGenScatter::MakeTransform(Loc, Normal, Entry, 0.f, 0.f);
	const float TiltDeg = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(T.GetUnitAxis(EAxis::Z), FVector::UpVector)));
	TestNearlyEqual(TEXT("Align 0.5 -> 22.5 deg tilt"), TiltDeg, 22.5f, 0.05f);
	return true;
}

#endif
