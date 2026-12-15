#include "WorldGenErosion.h"
#include "WorldGenHeightfield.h"
#include "WorldGenRandom.h"
#include "WorldGenSettings.h"

void FWorldGenErosion::ApplyThermal(FWorldGenHeightfield& Field, const FWorldGenThermalSettings& Settings, float MetersPerVertex)
{
	// TODO(우석) #6
}

void FWorldGenErosion::HeightAndGradient(const FWorldGenHeightfield& Field, float X, float Y, float& OutHeight, FVector2f& OutGradient)
{
	// TODO(우석) #7
	OutHeight = 0.f;
	OutGradient = FVector2f::ZeroVector;
}

void FWorldGenErosion::ApplyHydraulic(FWorldGenHeightfield& Field, const FWorldGenHydraulicSettings& Settings, int32 WorldSeed)
{
	// TODO(우석) #8
	// Start with: FRandomStream Stream = FWorldGenRandom::MakeStream(WorldSeed, EWorldGenStage::Erosion);
}
