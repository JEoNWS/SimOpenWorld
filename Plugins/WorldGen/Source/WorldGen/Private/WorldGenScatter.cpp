#include "WorldGenScatter.h"
#include "WorldGenAnalysis.h"
#include "WorldGenBiomeSet.h"
#include "WorldGenHeightfield.h"
#include "WorldGenRandom.h"

bool FWorldGenScatter::WorldToCell(const FVector& WorldPosCm, const FVector& GridOriginCm, float MetersPerVertex,
	int32 SizeX, int32 SizeY, FIntPoint& OutCell)
{
	// TODO(우석) #1
	return false;
}

float FWorldGenScatter::Random01(int32 Seed, const FVector& WorldPosCm, uint32 Salt)
{
	// TODO(우석) #2
	return 0.f;
}

void FWorldGenScatter::ComputeBiomeWeight(const TArray<uint8>& BiomeMap, int32 SizeX, int32 SizeY, uint8 Biome, int32 RadiusCells,
	FWorldGenHeightfield& OutWeight)
{
	OutWeight.Init(SizeX, SizeY);
	// TODO(우석) #3
}

int32 FWorldGenScatter::PickEntry(const TArray<FWorldGenScatterEntry>& Entries, const TArray<int32>& EntryBiomes,
	int32 Biome, float SlopeDeg, float DensityScale, float Roll)
{
	// TODO(우석) #4
	return INDEX_NONE;
}

FTransform FWorldGenScatter::MakeTransform(const FVector& LocationCm, const FVector& SurfaceNormal, const FWorldGenScatterEntry& Entry,
	float RollYaw, float RollScale)
{
	// TODO(우석) #5
	return FTransform(LocationCm);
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
