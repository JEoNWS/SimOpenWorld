#pragma once

#include "CoreMinimal.h"

/**
 * A plain float height grid in meters, row-major (X fastest).
 *
 * Every stage reads and writes plain grids like this instead of touching the Landscape directly.
 * That keeps the algorithms testable without a level, and the data portable: a .r16 file
 * written here can be imported by UE Landscape or by a Houdini heightfield later.
 */
struct WORLDGEN_API FWorldGenHeightfield
{
	int32 SizeX = 0;
	int32 SizeY = 0;
	TArray<float> Heights;

	void Init(int32 InSizeX, int32 InSizeY, float InitialHeight = 0.f);

	bool IsValid() const { return SizeX > 0 && SizeY > 0 && Heights.Num() == SizeX * SizeY; }

	FORCEINLINE int32 Index(int32 X, int32 Y) const { return Y * SizeX + X; }
	FORCEINLINE float Get(int32 X, int32 Y) const { return Heights[Index(X, Y)]; }
	FORCEINLINE void Set(int32 X, int32 Y, float Value) { Heights[Index(X, Y)] = Value; }

	/** Clamped bilinear sample at a fractional grid position. */
	float SampleBilinear(float X, float Y) const;

	void GetMinMax(float& OutMin, float& OutMax) const;

	/** Maps [MinHeight, MaxHeight] meters onto the full uint16 range, as Landscape import expects. */
	TArray<uint16> ToUInt16(float MinHeight, float MaxHeight) const;

	/** Writes a little-endian 16-bit raw file (.r16) for Landscape import. */
	bool SaveR16(const FString& FilePath, float MinHeight, float MaxHeight) const;
};
