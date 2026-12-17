#pragma once

#include "CoreMinimal.h"

struct FWorldGenHeightfield;

/** Writes maps as PNG so you can look at each step without building a Landscape. */
struct WORLDGEN_API FWorldGenDebugImage
{
	/** Grayscale: Min -> black, Max -> white. If Min >= Max, the map's own min..max is used. */
	static bool SaveGray(const FWorldGenHeightfield& Map, const FString& FilePath, float Min = 0.f, float Max = 0.f);

	/** One color per cell. */
	static bool SaveColor(int32 SizeX, int32 SizeY, const TArray<FColor>& Pixels, const FString& FilePath);
};
