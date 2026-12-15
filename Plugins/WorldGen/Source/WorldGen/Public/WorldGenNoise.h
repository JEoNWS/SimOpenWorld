#pragma once

#include "CoreMinimal.h"

/** Octave settings shared by FBm, Ridged and Warp. */
struct FWorldGenFBmParams
{
	int32 Octaves = 6;
	/** Frequency multiplier per octave (usually 2). */
	float Lacunarity = 2.f;
	/** Amplitude multiplier per octave (usually 0.5). Also called persistence. */
	float Gain = 0.5f;
};

/**
 * Seeded 2D gradient (Perlin) noise and the fractal functions built on it.
 *
 * Why not FMath::PerlinNoise2D: it has no seed, so every world would get the same terrain.
 * Here the seed shuffles a permutation table, which changes which gradient sits on each lattice point.
 *
 * Coordinates are in "noise space": one unit = one lattice cell. The caller divides world meters
 * by a feature size before calling (see FWorldGenTerrain::SampleHeight).
 *
 * See docs/study/M2.md for the assignment order and hints.
 */
class WORLDGEN_API FWorldGenNoise
{
public:
	explicit FWorldGenNoise(int32 Seed);

	/**
	 * TODO(우석) #1
	 * Classic 2D gradient noise. Returns roughly [-0.71, 0.71] (that is fine, do not rescale).
	 * Must be exactly 0 on integer coordinates, continuous, and identical for the same seed.
	 */
	float Perlin(float X, float Y) const;

	/**
	 * TODO(우석) #2
	 * Fractal Brownian motion: sum of Params.Octaves Perlin layers.
	 * Each octave multiplies frequency by Lacunarity and amplitude by Gain.
	 * Divide by the sum of amplitudes so the result stays in Perlin's range.
	 * With Octaves = 1 it must equal Perlin(X, Y).
	 */
	float FBm(float X, float Y, const FWorldGenFBmParams& Params) const;

	/**
	 * TODO(우석) #3
	 * Ridged multifractal: per octave use (1 - |Perlin|)^2, so zero crossings become sharp ridges.
	 * Normalize by the sum of amplitudes. Result must be in [0, 1].
	 */
	float Ridged(float X, float Y, const FWorldGenFBmParams& Params) const;

	/**
	 * TODO(우석) #4
	 * Domain warp: offset (X, Y) by two FBm samples taken at shifted positions, times Strength.
	 * Use the original X and Y for both samples. Strength 0 must leave the point unchanged.
	 */
	void Warp(float& X, float& Y, float Strength, const FWorldGenFBmParams& Params) const;

protected:
	/** Perlin's smootherstep 6t^5 - 15t^4 + 10t^3: zero first and second derivative at 0 and 1. */
	static FORCEINLINE float Fade(float T) { return T * T * T * (T * (T * 6.f - 15.f) + 10.f); }

	/** Lattice hash in [0, 255]. Works for negative coordinates too (two's complement & 255). */
	FORCEINLINE int32 Hash(int32 X, int32 Y) const { return Perm[(Perm[X & 255] + Y) & 255]; }

	/** One of 8 unit gradients chosen by a hash. */
	static FVector2f Gradient(int32 HashValue);

	uint8 Perm[256];
};
