#include "WorldGenDebugImage.h"
#include "WorldGenHeightfield.h"
#include "ImageCore.h"
#include "ImageUtils.h"

bool FWorldGenDebugImage::SaveGray(const FWorldGenHeightfield& Map, const FString& FilePath, float Min, float Max)
{
	if (!Map.IsValid())
	{
		return false;
	}
	if (Min >= Max)
	{
		Map.GetMinMax(Min, Max);
		if (Min >= Max)
		{
			Max = Min + 1.f;
		}
	}

	const TArray<uint16> Values = Map.ToUInt16(Min, Max);
	FImage Image(Map.SizeX, Map.SizeY, ERawImageFormat::G16, EGammaSpace::Linear);
	FMemory::Memcpy(Image.RawData.GetData(), Values.GetData(), Values.Num() * sizeof(uint16));
	return FImageUtils::SaveImageByExtension(*FilePath, Image);
}

bool FWorldGenDebugImage::SaveColor(int32 SizeX, int32 SizeY, const TArray<FColor>& Pixels, const FString& FilePath)
{
	if (Pixels.Num() != SizeX * SizeY)
	{
		return false;
	}
	FImage Image(SizeX, SizeY, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
	FMemory::Memcpy(Image.RawData.GetData(), Pixels.GetData(), Pixels.Num() * sizeof(FColor));
	return FImageUtils::SaveImageByExtension(*FilePath, Image);
}
