#include "WorldGenManager.h"
#include "WorldGenModule.h"
#include "WorldGenRandom.h"
#include "WorldGenSettings.h"
#include "WorldGenTerrain.h"
#include "WorldGenErosion.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Components/SceneComponent.h"
#include "Misc/Paths.h"

AWorldGenManager::AWorldGenManager()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AWorldGenManager::Generate()
{
	if (!Settings)
	{
		UE_LOG(LogWorldGen, Warning, TEXT("WorldGen: assign a WorldGenSettings asset first."));
		return;
	}

	LogStageSeeds();

	const int32 N = Settings->HeightmapResolution;
	const int32 Seed = Settings->WorldSeed;
	double T0 = FPlatformTime::Seconds();

	FWorldGenTerrain::Generate(Settings->Terrain, Seed, N, Settings->MetersPerVertex, Heightfield);
	const double TerrainSec = FPlatformTime::Seconds() - T0;

	T0 = FPlatformTime::Seconds();
	if (Settings->Thermal.bEnabled)
	{
		FWorldGenErosion::ApplyThermal(Heightfield, Settings->Thermal, Settings->MetersPerVertex);
	}
	const double ThermalSec = FPlatformTime::Seconds() - T0;

	T0 = FPlatformTime::Seconds();
	if (Settings->Hydraulic.bEnabled)
	{
		FWorldGenErosion::ApplyHydraulic(Heightfield, Settings->Hydraulic, Seed);
	}
	const double HydraulicSec = FPlatformTime::Seconds() - T0;

	float MinH, MaxH;
	Heightfield.GetMinMax(MinH, MaxH);
	UE_LOG(LogWorldGen, Log, TEXT("WorldGen: seed %d, %dx%d (%.0f m), height %.1f..%.1f m | terrain %.2fs, thermal %.2fs, hydraulic %.2fs"),
		Seed, N, N, Settings->GetWorldSizeMeters(), MinH, MaxH, TerrainSec, ThermalSec, HydraulicSec);

	if (MinH < Settings->MinHeightMeters || MaxH > Settings->MaxHeightMeters)
	{
		UE_LOG(LogWorldGen, Warning, TEXT("WorldGen: heights exceed the export range %.0f..%.0f m and will be clipped in .r16."),
			Settings->MinHeightMeters, Settings->MaxHeightMeters);
	}
}

void AWorldGenManager::ExportHeightmap()
{
	if (!Settings || !Heightfield.IsValid())
	{
		UE_LOG(LogWorldGen, Warning, TEXT("WorldGen: run Generate before exporting."));
		return;
	}

	const FString FilePath = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("WorldGen"),
		FString::Printf(TEXT("Height_%d.r16"), Settings->WorldSeed));

	if (Heightfield.SaveR16(FilePath, Settings->MinHeightMeters, Settings->MaxHeightMeters))
	{
		UE_LOG(LogWorldGen, Log, TEXT("WorldGen: wrote %s"), *FilePath);

		// Quick look without importing a Landscape: 16-bit grayscale PNG, stretched to this field's own min..max.
		float MinH, MaxH;
		Heightfield.GetMinMax(MinH, MaxH);
		if (MaxH > MinH)
		{
			const TArray<uint16> Values = Heightfield.ToUInt16(MinH, MaxH);
			FImage Image(Heightfield.SizeX, Heightfield.SizeY, ERawImageFormat::G16, EGammaSpace::Linear);
			FMemory::Memcpy(Image.RawData.GetData(), Values.GetData(), Values.Num() * sizeof(uint16));
			const FString PngPath = FPaths::ChangeExtension(FilePath, TEXT("png"));
			if (FImageUtils::SaveImageByExtension(*PngPath, Image))
			{
				UE_LOG(LogWorldGen, Log, TEXT("WorldGen: preview %s"), *PngPath);
			}
		}
	}
	else
	{
		UE_LOG(LogWorldGen, Error, TEXT("WorldGen: failed to write %s"), *FilePath);
	}
}

void AWorldGenManager::LogStageSeeds() const
{
	const EWorldGenStage Stages[] = {
		EWorldGenStage::Terrain, EWorldGenStage::Erosion, EWorldGenStage::Biome,
		EWorldGenStage::Scatter, EWorldGenStage::Roads, EWorldGenStage::Landmarks };

	for (const EWorldGenStage Stage : Stages)
	{
		UE_LOG(LogWorldGen, Log, TEXT("  %-10s seed %d"),
			FWorldGenRandom::GetStageName(Stage), FWorldGenRandom::DeriveStageSeed(Settings->WorldSeed, Stage));
	}
}
