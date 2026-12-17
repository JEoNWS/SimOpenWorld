#include "WorldGenBiomeMap.h"
#include "WorldGenHeightfield.h"

bool FWorldGenBiomeMap::Matches(const FWorldGenBiomeRule& Rule, float HeightM, float SlopeDeg, float Moisture, float TemperatureC)
{
	// TODO(우석) #4
	return false;
}

void FWorldGenBiomeMap::Classify(const TArray<FWorldGenBiomeRule>& Rules,
	const FWorldGenHeightfield& Height, const FWorldGenHeightfield& Slope,
	const FWorldGenHeightfield& Moisture, const FWorldGenHeightfield& Temperature,
	TArray<uint8>& OutBiome)
{
	OutBiome.Init(0, Height.Heights.Num());
	// TODO(우석) #5
}
