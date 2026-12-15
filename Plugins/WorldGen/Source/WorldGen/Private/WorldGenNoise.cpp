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
	// TODO(우석) #1
	// 1. Lattice cell: X0 = floor(X), Y0 = floor(Y). Local position: Fx = X - X0, Fy = Y - Y0.
	// 2. For each of the 4 corners (0,0) (1,0) (0,1) (1,1):
	//      gradient = Gradient(Hash(X0 + cx, Y0 + cy))
	//      dot = gradient . (Fx - cx, Fy - cy)
	// 3. Blend the 4 dots with U = Fade(Fx), V = Fade(Fy): lerp in X, then in Y.
	return 0.f;
}

float FWorldGenNoise::FBm(float X, float Y, const FWorldGenFBmParams& Params) const
{
	// TODO(우석) #2
	return 0.f;
}

float FWorldGenNoise::Ridged(float X, float Y, const FWorldGenFBmParams& Params) const
{
	// TODO(우석) #3
	return 0.f;
}

void FWorldGenNoise::Warp(float& X, float& Y, float Strength, const FWorldGenFBmParams& Params) const
{
	// TODO(우석) #4
	// Hint: sample FBm at (X + 5.2, Y + 1.3) and (X + 1.7, Y + 9.2) so the two offsets are unrelated.
}
