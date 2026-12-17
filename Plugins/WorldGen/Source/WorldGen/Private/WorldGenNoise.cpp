#include "WorldGenNoise.h"
#include "Math/RandomStream.h"

FWorldGenNoise::FWorldGenNoise(int32 Seed)
{
	for (int32 i = 0; i < 256; ++i)
	{
		Perm[i] = static_cast<uint8>(i);
	}

	// Fisher-Yates shuffle with a seeded stream: same seed -> same table -> same noise.
	FRandomStream Stream(Seed);
	for (int32 i = 255; i > 0; --i)
	{
		const int32 j = Stream.RandRange(0, i);
		Swap(Perm[i], Perm[j]);
	}
}

FVector2f FWorldGenNoise::Gradient(int32 HashValue)
{
	static const FVector2f Gradients[8] = {
		FVector2f(1.f, 0.f), FVector2f(-1.f, 0.f), FVector2f(0.f, 1.f), FVector2f(0.f, -1.f),
		FVector2f(UE_INV_SQRT_2, UE_INV_SQRT_2), FVector2f(-UE_INV_SQRT_2, UE_INV_SQRT_2),
		FVector2f(UE_INV_SQRT_2, -UE_INV_SQRT_2), FVector2f(-UE_INV_SQRT_2, -UE_INV_SQRT_2) };
	return Gradients[HashValue & 7];
}

float FWorldGenNoise::Perlin(float X, float Y) const
{
	// 가장 기울기가 길 때 (법선 : 루트2 / 2 이기 떄문에 0.7정도)
	
	float X0 = floor(X);
	float Y0 = floor(Y);
	
	float FX = X - X0;
	float FY = Y - Y0;
	
	FVector2f gradientUL = Gradient(Hash(X0 + 0, Y0 + 0));
	float dotUL = gradientUL.Dot(FVector2f(FX - 0, FY - 0));
	FVector2f gradientUR = Gradient(Hash(X0 + 1, Y0 + 0));
	float dotUR = gradientUR.Dot(FVector2f(FX - 1, FY - 0));
	FVector2f gradientDL = Gradient(Hash(X0 + 0, Y0 + 1));
	float dotDL = gradientDL.Dot(FVector2f(FX - 0, FY - 1));
	FVector2f gradientDR = Gradient(Hash(X0 + 1, Y0 + 1));
	float dotDR = gradientDR.Dot(FVector2f(FX - 1, FY - 1));

	float u = Fade(FX);
	float v = Fade(FY);
	
	float top = FMath::Lerp(dotUL, dotUR, u);
	float bottom = FMath::Lerp(dotDL, dotDR, u);
	float noise = FMath::Lerp(top, bottom, v);
	
	return noise;
}

float FWorldGenNoise::FBm(float X, float Y, const FWorldGenFBmParams& Params) const
{
	// Octaves 가 줄어들면 맨들맨들, Gain이 커지면 높이 차이가 커짐(노이즈의 영향이 커짐)
	
	float frequency = 1.0f;
	float amplitude = 1.0f;
	float sum = 0.0f;
	float amplitudeSum = 0.0f;
	
	for (int i = 0; i < Params.Octaves; i++)
	{
		sum += Perlin(X * frequency, Y * frequency) * amplitude;
		amplitudeSum += amplitude;
		frequency *= Params.Lacunarity;
		amplitude *= Params.Gain;
	}
	
	return sum / amplitudeSum;
}

float FWorldGenNoise::Ridged(float X, float Y, const FWorldGenFBmParams& Params) const
{
	float frequency = 1.0f;
	float amplitude = 1.0f;
	float sum = 0.0f;
	float amplitudeSum = 0.0f;
	float weight = 1.0f;
	
	for (int i = 0; i < Params.Octaves; i++)
	{
		float signal = (1 - FMath::Abs(Perlin(X * frequency, Y * frequency))) * weight;
		sum += signal * signal * amplitude;
		amplitudeSum += amplitude;
		frequency *= Params.Lacunarity;
		amplitude *= Params.Gain;
		weight = signal;
	}
	
	return sum / amplitudeSum;
}

void FWorldGenNoise::Warp(float& X, float& Y, float Strength, const FWorldGenFBmParams& Params) const
{
	float oriX = X;
	float oriY = Y;
	X = oriX + Strength * FBm(oriX + 5.2, oriY + 1.3, Params);
	Y = oriY + Strength * FBm(oriX + 1.7, oriY + 9.2, Params);
}
