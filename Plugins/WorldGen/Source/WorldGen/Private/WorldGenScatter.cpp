#include "WorldGenScatter.h"
#include "WorldGenAnalysis.h"
#include "WorldGenBiomeSet.h"
#include "WorldGenHeightfield.h"
#include "WorldGenRandom.h"

bool FWorldGenScatter::WorldToCell(const FVector& WorldPosCm, const FVector& GridOriginCm, float MetersPerVertex,
	int32 SizeX, int32 SizeY, FIntPoint& OutCell)
{
	FVector diff = WorldPosCm - GridOriginCm;
	diff /= 100.0f * MetersPerVertex;
	int x = FMath::RoundToInt(diff.X);
	int y = FMath::RoundToInt(diff.Y);
	
	if (x < 0 || x >= SizeX || y < 0 || y >= SizeY)
		return false;
	else
	{
		OutCell = FIntPoint(x, y);
		return true;
	}
}

float FWorldGenScatter::Random01(int32 Seed, const FVector& WorldPosCm, uint32 Salt)
{
	uint32 x = FMath::RoundToInt(WorldPosCm.X);
	uint32 y = FMath::RoundToInt(WorldPosCm.Y);
	uint64 value = FWorldGenRandom::Mix64(Seed);
	value = FWorldGenRandom::Mix64(value ^ x);
	value = FWorldGenRandom::Mix64(value ^ y);
	value = FWorldGenRandom::Mix64(value ^ Salt);
	
	float res = static_cast<float>(value >> (64 - 24)) / (1 << 24);
	return res;
}

void FWorldGenScatter::ComputeBiomeWeight(const TArray<uint8>& BiomeMap, int32 SizeX, int32 SizeY, uint8 Biome, int32 RadiusCells,
	FWorldGenHeightfield& OutWeight)
{
	OutWeight.Init(SizeX, SizeY);
	for (int y = 0; y < SizeY; y++)
	{
		for (int x = 0; x < SizeX; x++)
		{
			if (BiomeMap[OutWeight.Index(x, y)] == Biome)
				OutWeight.Set(x, y, 1.0f);
			else
				OutWeight.Set(x, y, 0.0f);
		}
	}
	FWorldGenAnalysis::BoxBlur(OutWeight, RadiusCells);
	for (int y = 0; y < SizeY; y++)
	{
		for (int x = 0; x < SizeX; x++)
		{
			float height = OutWeight.Get(x, y);
			height = FMath::Clamp((height - 0.5f) * 2, 0, 1);
			OutWeight.Set(x, y, height);
		}
	}
}

int32 FWorldGenScatter::PickEntry(const TArray<FWorldGenScatterEntry>& Entries, const TArray<int32>& EntryBiomes,
	int32 Biome, float SlopeDeg, float DensityScale, float Roll)
{
	TArray<float> endAnchor;
	endAnchor.Init(0.0f, 1);
	for (int i = 0; i < EntryBiomes.Num(); i++)
	{
		float last = endAnchor.Last();
		if (EntryBiomes[i] == Biome && Entries[i].SlopeRange.Contains(SlopeDeg))
		{
			endAnchor.Add(last + Entries[i].Density);
		}
		else
		{
			endAnchor.Add(last);
		}
	}
	if (endAnchor.Last() > 1)
	{
		for (int i = 0; i < endAnchor.Num(); i++)
			endAnchor[i] /= endAnchor.Last();
	}
		
	int32 index = INDEX_NONE;
	for (int i = 1; i < endAnchor.Num(); i++)
	{
		if (Roll < endAnchor[i] * DensityScale)
		{
			index = i - 1;
			break;
		}
	}
	
	return index;
}

FTransform FWorldGenScatter::MakeTransform(const FVector& LocationCm, const FVector& SurfaceNormal, const FWorldGenScatterEntry& Entry,
	float RollYaw, float RollScale)
{
	float scale = FMath::Lerp(Entry.ScaleRange.Min, Entry.ScaleRange.Max, RollScale);
	FVector ScaleVector = FVector(scale, scale, scale);
	
	FQuat rot = FQuat(FVector(0, 0, 1), RollYaw * FMath::DegreesToRadians(360.0f));
	
	FVector rotVector = FMath::Lerp(FVector(0, 0, 1), SurfaceNormal, Entry.AlignToNormal);
	rotVector.Normalize();
	FQuat rotation = FQuat::FindBetweenNormals(FVector(0, 0, 1), rotVector);
	
	return FTransform(rotation * rot, LocationCm, ScaleVector);
}

TArray<int32> FWorldGenScatter::ResolveBiomeIndices(const TArray<FWorldGenScatterEntry>& Entries, const TArray<FWorldGenBiomeRule>& Biomes)
{
	TArray<int32> Result;
	Result.Reserve(Entries.Num());
	for (const FWorldGenScatterEntry& Entry : Entries)
	{
		Result.Add(Biomes.IndexOfByPredicate([&Entry](const FWorldGenBiomeRule& Rule) { return Rule.Name == Entry.Biome; }));
	}
	return Result;
}

FVector FWorldGenScatter::NormalAt(const FWorldGenHeightfield& Height, int32 X, int32 Y, float MetersPerVertex)
{
	// Same neighbors as the slope in M3: both sides inside, one side on the border.
	const int32 X0 = FMath::Max(X - 1, 0);
	const int32 X1 = FMath::Min(X + 1, Height.SizeX - 1);
	const int32 Y0 = FMath::Max(Y - 1, 0);
	const int32 Y1 = FMath::Min(Y + 1, Height.SizeY - 1);

	const float DhDx = X1 > X0 ? (Height.Get(X1, Y) - Height.Get(X0, Y)) / ((X1 - X0) * MetersPerVertex) : 0.f;
	const float DhDy = Y1 > Y0 ? (Height.Get(X, Y1) - Height.Get(X, Y0)) / ((Y1 - Y0) * MetersPerVertex) : 0.f;

	// The surface z = h(x, y) has normal (-dh/dx, -dh/dy, 1).
	return FVector(-DhDx, -DhDy, 1.f).GetSafeNormal();
}
