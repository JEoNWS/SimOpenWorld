#include "WorldGenRandom.h"
#include "Misc/Crc.h"

uint64 FWorldGenRandom::Mix64(uint64 Value)
{
	Value += 0x9E3779B97F4A7C15ull;
	Value = (Value ^ (Value >> 30)) * 0xBF58476D1CE4E5B9ull;
	Value = (Value ^ (Value >> 27)) * 0x94D049BB133111EBull;
	return Value ^ (Value >> 31);
}

const TCHAR* FWorldGenRandom::GetStageName(EWorldGenStage Stage)
{
	switch (Stage)
	{
	case EWorldGenStage::Terrain:   return TEXT("Terrain");
	case EWorldGenStage::Erosion:   return TEXT("Erosion");
	case EWorldGenStage::Biome:     return TEXT("Biome");
	case EWorldGenStage::Scatter:   return TEXT("Scatter");
	case EWorldGenStage::Roads:     return TEXT("Roads");
	case EWorldGenStage::Landmarks: return TEXT("Landmarks");
	default:                        checkNoEntry(); return TEXT("Unknown");
	}
}

int32 FWorldGenRandom::DeriveStageSeed(int32 WorldSeed, EWorldGenStage Stage)
{
	const uint64 StageHash = FCrc::StrCrc32(GetStageName(Stage));
	const uint64 Mixed = Mix64((static_cast<uint64>(static_cast<uint32>(WorldSeed)) << 32) ^ StageHash);
	return static_cast<int32>(Mixed & 0x7FFFFFFF);
}

int32 FWorldGenRandom::DeriveCellSeed(int32 StageSeed, const FIntPoint& Cell)
{
	uint64 Value = Mix64(static_cast<uint32>(StageSeed));
	Value = Mix64(Value ^ static_cast<uint32>(Cell.X));
	Value = Mix64(Value ^ (static_cast<uint64>(static_cast<uint32>(Cell.Y)) << 32));
	return static_cast<int32>(Value & 0x7FFFFFFF);
}

FRandomStream FWorldGenRandom::MakeStream(int32 WorldSeed, EWorldGenStage Stage)
{
	return FRandomStream(DeriveStageSeed(WorldSeed, Stage));
}

FRandomStream FWorldGenRandom::MakeCellStream(int32 WorldSeed, EWorldGenStage Stage, const FIntPoint& Cell)
{
	return FRandomStream(DeriveCellSeed(DeriveStageSeed(WorldSeed, Stage), Cell));
}
