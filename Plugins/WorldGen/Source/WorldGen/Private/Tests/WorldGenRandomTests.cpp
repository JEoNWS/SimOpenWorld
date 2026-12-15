#include "Misc/AutomationTest.h"
#include "WorldGenRandom.h"
#include "WorldGenHeightfield.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenSeedDeterminismTest, "WorldGen.Seed.Determinism",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenSeedDeterminismTest::RunTest(const FString& Parameters)
{
	const int32 A = FWorldGenRandom::DeriveStageSeed(1337, EWorldGenStage::Terrain);
	const int32 B = FWorldGenRandom::DeriveStageSeed(1337, EWorldGenStage::Terrain);
	TestEqual(TEXT("Same world seed and stage give the same seed"), A, B);

	const int32 Scatter = FWorldGenRandom::DeriveStageSeed(1337, EWorldGenStage::Scatter);
	TestNotEqual(TEXT("Different stages give different seeds"), A, Scatter);

	const int32 OtherWorld = FWorldGenRandom::DeriveStageSeed(1338, EWorldGenStage::Terrain);
	TestNotEqual(TEXT("Different world seeds give different seeds"), A, OtherWorld);

	const int32 Cell00 = FWorldGenRandom::DeriveCellSeed(A, FIntPoint(0, 0));
	const int32 Cell10 = FWorldGenRandom::DeriveCellSeed(A, FIntPoint(1, 0));
	const int32 Cell01 = FWorldGenRandom::DeriveCellSeed(A, FIntPoint(0, 1));
	TestNotEqual(TEXT("Neighbor cells (x) differ"), Cell00, Cell10);
	TestNotEqual(TEXT("Neighbor cells (y) differ"), Cell00, Cell01);
	TestNotEqual(TEXT("Cell (1,0) and (0,1) differ"), Cell10, Cell01);
	TestTrue(TEXT("Seeds are non-negative"), A >= 0 && Cell00 >= 0);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenHeightfieldTest, "WorldGen.Heightfield.Basics",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenHeightfieldTest::RunTest(const FString& Parameters)
{
	FWorldGenHeightfield Field;
	Field.Init(2, 2, 0.f);
	Field.Set(1, 0, 10.f);
	Field.Set(1, 1, 10.f);

	TestEqual(TEXT("Bilinear midpoint"), Field.SampleBilinear(0.5f, 0.5f), 5.f);
	TestEqual(TEXT("Clamped outside"), Field.SampleBilinear(5.f, 0.f), 10.f);

	const TArray<uint16> Values = Field.ToUInt16(0.f, 10.f);
	TestEqual(TEXT("Min maps to 0"), static_cast<int32>(Values[0]), 0);
	TestEqual(TEXT("Max maps to 65535"), static_cast<int32>(Values[1]), 65535);

	return true;
}

#endif
