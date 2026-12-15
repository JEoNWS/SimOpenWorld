#include "WorldGenHeightfield.h"
#include "Misc/FileHelper.h"

void FWorldGenHeightfield::Init(int32 InSizeX, int32 InSizeY, float InitialHeight)
{
	check(InSizeX > 0 && InSizeY > 0);
	SizeX = InSizeX;
	SizeY = InSizeY;
	Heights.Init(InitialHeight, SizeX * SizeY);
}

float FWorldGenHeightfield::SampleBilinear(float X, float Y) const
{
	check(IsValid());
	X = FMath::Clamp(X, 0.f, static_cast<float>(SizeX - 1));
	Y = FMath::Clamp(Y, 0.f, static_cast<float>(SizeY - 1));

	const int32 X0 = FMath::FloorToInt32(X);
	const int32 Y0 = FMath::FloorToInt32(Y);
	const int32 X1 = FMath::Min(X0 + 1, SizeX - 1);
	const int32 Y1 = FMath::Min(Y0 + 1, SizeY - 1);
	const float Tx = X - X0;
	const float Ty = Y - Y0;

	const float Top = FMath::Lerp(Get(X0, Y0), Get(X1, Y0), Tx);
	const float Bottom = FMath::Lerp(Get(X0, Y1), Get(X1, Y1), Tx);
	return FMath::Lerp(Top, Bottom, Ty);
}

void FWorldGenHeightfield::GetMinMax(float& OutMin, float& OutMax) const
{
	OutMin = TNumericLimits<float>::Max();
	OutMax = TNumericLimits<float>::Lowest();
	for (const float H : Heights)
	{
		OutMin = FMath::Min(OutMin, H);
		OutMax = FMath::Max(OutMax, H);
	}
}

TArray<uint16> FWorldGenHeightfield::ToUInt16(float MinHeight, float MaxHeight) const
{
	check(MaxHeight > MinHeight);
	TArray<uint16> Out;
	Out.SetNumUninitialized(Heights.Num());
	const float InvRange = 1.f / (MaxHeight - MinHeight);
	for (int32 i = 0; i < Heights.Num(); ++i)
	{
		const float Normalized = FMath::Clamp((Heights[i] - MinHeight) * InvRange, 0.f, 1.f);
		Out[i] = static_cast<uint16>(FMath::RoundToInt32(Normalized * 65535.f));
	}
	return Out;
}

bool FWorldGenHeightfield::SaveR16(const FString& FilePath, float MinHeight, float MaxHeight) const
{
	if (!IsValid() || MaxHeight <= MinHeight)
	{
		return false;
	}

	const TArray<uint16> Values = ToUInt16(MinHeight, MaxHeight);
	TArray<uint8> Bytes;
	Bytes.SetNumUninitialized(Values.Num() * 2);
	for (int32 i = 0; i < Values.Num(); ++i)
	{
		Bytes[i * 2 + 0] = static_cast<uint8>(Values[i] & 0xFF);
		Bytes[i * 2 + 1] = static_cast<uint8>(Values[i] >> 8);
	}
	return FFileHelper::SaveArrayToFile(Bytes, *FilePath);
}
