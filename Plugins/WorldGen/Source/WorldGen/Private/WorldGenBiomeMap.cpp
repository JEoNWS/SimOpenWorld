#include "WorldGenBiomeMap.h"
#include "WorldGenHeightfield.h"

bool FWorldGenBiomeMap::Matches(const FWorldGenBiomeRule& Rule, float HeightM, float SlopeDeg, float Moisture, float TemperatureC)
{
	if (!Rule.HeightRange.Contains(HeightM))
		return false;
	if (!Rule.SlopeRange.Contains(SlopeDeg))
		return false;
	if (!Rule.MoistureRange.Contains(Moisture))
		return false;
	if (!Rule.TemperatureRange.Contains(TemperatureC))
		return false;
	
	return true;
}

void FWorldGenBiomeMap::Classify(const TArray<FWorldGenBiomeRule>& Rules,
	const FWorldGenHeightfield& Height, const FWorldGenHeightfield& Slope,
	const FWorldGenHeightfield& Moisture, const FWorldGenHeightfield& Temperature,
	TArray<uint8>& OutBiome)
{
	OutBiome.Init(0, Height.Heights.Num());
	for (int y = 0; y < Height.SizeY; y++)
	{
		for (int x = 0; x < Height.SizeX; x++)
		{
			TArray<int> matches;
			for (int i = 0; i < Rules.Num(); i++)
			{
				if (Matches(Rules[i], Height.Get(x, y), Slope.Get(x, y), Moisture.Get(x, y), Temperature.Get(x, y)))
					matches.Add(i);
			}

			if (matches.Num() == 0)
				OutBiome[Height.Index(x, y)] = 0;
			else
			{
				int maxPriority = -1;
				int index = 0;
				for (int i = 0; i < matches.Num(); i++)
				{
					if (Rules[matches[i]].Priority > maxPriority)
					{
						maxPriority = Rules[matches[i]].Priority;
						index = i;
					}
				}

				OutBiome[Height.Index(x,y)] = matches[index];
			}
		}
	}
}
