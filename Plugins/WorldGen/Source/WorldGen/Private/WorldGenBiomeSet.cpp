#include "WorldGenBiomeSet.h"

namespace
{
	FWorldGenBiomeRule MakeRule(const TCHAR* Name, FColor Color, int32 Priority)
	{
		FWorldGenBiomeRule Rule;
		Rule.Name = Name;
		Rule.DebugColor = Color;
		Rule.Priority = Priority;
		return Rule;
	}
}

UWorldGenBiomeSet::UWorldGenBiomeSet()
{
	// 0: Grassland. Fallback, matches everything at the lowest priority.
	Biomes.Add(MakeRule(TEXT("Grassland"), FColor(140, 180, 80), 0));

	// 1: Forest. Gentle and fairly wet ground.
	FWorldGenBiomeRule Forest = MakeRule(TEXT("Forest"), FColor(35, 95, 40), 1);
	Forest.SlopeRange = FFloatInterval(0.f, 30.f);
	Forest.MoistureRange = FFloatInterval(0.35f, 1.f);
	Biomes.Add(Forest);

	// 2: Wetland. Flat ground where a lot of water gathers (river banks).
	FWorldGenBiomeRule Wetland = MakeRule(TEXT("Wetland"), FColor(60, 130, 160), 2);
	Wetland.SlopeRange = FFloatInterval(0.f, 8.f);
	Wetland.MoistureRange = FFloatInterval(0.7f, 1.f);
	Biomes.Add(Wetland);

	// 3: Rock. Too steep for soil, whatever the moisture.
	FWorldGenBiomeRule Rock = MakeRule(TEXT("Rock"), FColor(125, 115, 105), 3);
	Rock.SlopeRange = FFloatInterval(32.f, 90.f);
	Biomes.Add(Rock);

	// 4: Snow. Cold peaks. Beats everything.
	FWorldGenBiomeRule Snow = MakeRule(TEXT("Snow"), FColor(240, 240, 245), 4);
	Snow.TemperatureRange = FFloatInterval(-100.f, 0.f);
	Biomes.Add(Snow);
}
