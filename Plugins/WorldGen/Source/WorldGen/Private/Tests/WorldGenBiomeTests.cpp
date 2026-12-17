// M3 tests for TODO(우석) #4-#5. Run: Tools > Test Automation > filter "WorldGen.Biome".

#include "Misc/AutomationTest.h"
#include "WorldGenBiomeMap.h"
#include "WorldGenHeightfield.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenBiomeMatchTest, "WorldGen.Biome.4_Matches",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenBiomeMatchTest::RunTest(const FString& Parameters)
{
	FWorldGenBiomeRule Rule;
	Rule.HeightRange = FFloatInterval(100.f, 200.f);
	Rule.SlopeRange = FFloatInterval(0.f, 30.f);
	Rule.MoistureRange = FFloatInterval(0.5f, 1.f);
	Rule.TemperatureRange = FFloatInterval(-5.f, 10.f);

	TestTrue(TEXT("Inside every range"), FWorldGenBiomeMap::Matches(Rule, 150.f, 10.f, 0.7f, 0.f));
	TestTrue(TEXT("Both ends are included"), FWorldGenBiomeMap::Matches(Rule, 100.f, 30.f, 0.5f, 10.f));
	TestFalse(TEXT("Height too low"), FWorldGenBiomeMap::Matches(Rule, 99.f, 10.f, 0.7f, 0.f));
	TestFalse(TEXT("Too steep"), FWorldGenBiomeMap::Matches(Rule, 150.f, 31.f, 0.7f, 0.f));
	TestFalse(TEXT("Too dry"), FWorldGenBiomeMap::Matches(Rule, 150.f, 10.f, 0.4f, 0.f));
	TestFalse(TEXT("Too warm"), FWorldGenBiomeMap::Matches(Rule, 150.f, 10.f, 0.7f, 11.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldGenBiomeClassifyTest, "WorldGen.Biome.5_Classify",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorldGenBiomeClassifyTest::RunTest(const FString& Parameters)
{
	// Four cells, each a different situation. Only slope and moisture differ.
	FWorldGenHeightfield Height, Slope, Moisture, Temp;
	Height.Init(4, 1, 100.f);
	Temp.Init(4, 1, 10.f);
	Slope.Init(4, 1);
	Moisture.Init(4, 1);
	Slope.Heights = { 5.f, 40.f, 5.f, 5.f };
	Moisture.Heights = { 0.1f, 0.1f, 0.9f, 0.6f };

	TArray<FWorldGenBiomeRule> Rules;
	Rules.AddDefaulted(4);
	Rules[0].Name = TEXT("Fallback");
	Rules[0].MoistureRange = FFloatInterval(5.f, 6.f);          // never matches anything here
	Rules[1].Name = TEXT("Steep");
	Rules[1].SlopeRange = FFloatInterval(30.f, 90.f);
	Rules[1].Priority = 5;
	Rules[2].Name = TEXT("WetA");
	Rules[2].MoistureRange = FFloatInterval(0.5f, 1.f);
	Rules[2].Priority = 2;
	Rules[3].Name = TEXT("WetB");                               // same priority as WetA, later -> loses ties
	Rules[3].MoistureRange = FFloatInterval(0.8f, 1.f);
	Rules[3].Priority = 2;

	TArray<uint8> Out;
	FWorldGenBiomeMap::Classify(Rules, Height, Slope, Moisture, Temp, Out);

	if (!TestEqual(TEXT("One biome per cell"), Out.Num(), 4))
	{
		return false;
	}
	TestEqual(TEXT("Cell 0: nothing matches -> fallback 0"), static_cast<int32>(Out[0]), 0);
	TestEqual(TEXT("Cell 1: steep -> Steep"), static_cast<int32>(Out[1]), 1);
	TestEqual(TEXT("Cell 2: WetA and WetB tie on priority -> the earlier one (WetA)"), static_cast<int32>(Out[2]), 2);
	TestEqual(TEXT("Cell 3: only WetA matches"), static_cast<int32>(Out[3]), 2);

	// Higher priority beats an earlier rule.
	Rules[3].Priority = 3;
	FWorldGenBiomeMap::Classify(Rules, Height, Slope, Moisture, Temp, Out);
	TestEqual(TEXT("Cell 2: WetB now has higher priority -> WetB"), static_cast<int32>(Out[2]), 3);
	return true;
}

#endif
