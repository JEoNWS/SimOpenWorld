#include "WorldGenManager.h"
#include "WorldGenModule.h"
#include "WorldGenRandom.h"
#include "WorldGenSettings.h"
#include "WorldGenTerrain.h"
#include "WorldGenErosion.h"
#include "WorldGenAnalysis.h"
#include "WorldGenBiomeMap.h"
#include "WorldGenBiomeSet.h"
#include "WorldGenDebugImage.h"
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

	RunBiomeStage();
}

void AWorldGenManager::RunBiomeStage()
{
	const double T0 = FPlatformTime::Seconds();

	FWorldGenAnalysis::ComputeSlope(Heightfield, Settings->MetersPerVertex, SlopeMap);
	FWorldGenAnalysis::ComputeFlow(Heightfield, FlowMap);
	FWorldGenAnalysis::ComputeMoisture(FlowMap, Settings->MoistureBlurRadius, MoistureMap);
	FWorldGenAnalysis::ComputeTemperature(Heightfield, Settings->SeaLevelTemperatureC, Settings->LapseRateCPer1000m, TemperatureMap);

	float MinV, MaxV;
	SlopeMap.GetMinMax(MinV, MaxV);
	UE_LOG(LogWorldGen, Log, TEXT("  Slope       %.1f .. %.1f deg"), MinV, MaxV);
	FlowMap.GetMinMax(MinV, MaxV);
	UE_LOG(LogWorldGen, Log, TEXT("  Flow        %.0f .. %.0f cells"), MinV, MaxV);
	TemperatureMap.GetMinMax(MinV, MaxV);
	UE_LOG(LogWorldGen, Log, TEXT("  Temperature %.1f .. %.1f C"), MinV, MaxV);

	if (!Settings->BiomeSet || Settings->BiomeSet->Biomes.Num() == 0)
	{
		BiomeMap.Reset();
		UE_LOG(LogWorldGen, Warning, TEXT("WorldGen: no BiomeSet assigned, skipping biome classification."));
		return;
	}

	const TArray<FWorldGenBiomeRule>& Rules = Settings->BiomeSet->Biomes;
	FWorldGenBiomeMap::Classify(Rules, Heightfield, SlopeMap, MoistureMap, TemperatureMap, BiomeMap);

	// How much of the map each biome covers. A quick sanity check before opening any image.
	TArray<int32> Counts;
	Counts.Init(0, Rules.Num());
	for (const uint8 B : BiomeMap)
	{
		if (Counts.IsValidIndex(B))
		{
			++Counts[B];
		}
	}
	for (int32 i = 0; i < Rules.Num(); ++i)
	{
		UE_LOG(LogWorldGen, Log, TEXT("  Biome %-10s %5.1f%%"), *Rules[i].Name.ToString(), 100.0 * Counts[i] / FMath::Max(1, BiomeMap.Num()));
	}
	UE_LOG(LogWorldGen, Log, TEXT("WorldGen: biome stage %.2fs"), FPlatformTime::Seconds() - T0);
}

void AWorldGenManager::ExportDebugMaps()
{
	if (!Settings || !Heightfield.IsValid())
	{
		UE_LOG(LogWorldGen, Warning, TEXT("WorldGen: run Generate before exporting."));
		return;
	}

	const FString Dir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("WorldGen"), FString::Printf(TEXT("Debug_%d"), Settings->WorldSeed));

	// Slope: 0 deg black, 60 deg or more white.
	FWorldGenDebugImage::SaveGray(SlopeMap, Dir / TEXT("1_Slope.png"), 0.f, 60.f);

	// Flow on a log scale, otherwise only the single biggest river is visible.
	FWorldGenHeightfield LogFlow = FlowMap;
	for (float& F : LogFlow.Heights)
	{
		F = FMath::Loge(FMath::Max(F, 1.f));
	}
	FWorldGenDebugImage::SaveGray(LogFlow, Dir / TEXT("2_Flow.png"));

	FWorldGenDebugImage::SaveGray(MoistureMap, Dir / TEXT("3_Moisture.png"), 0.f, 1.f);
	FWorldGenDebugImage::SaveGray(TemperatureMap, Dir / TEXT("4_Temperature.png"));

	if (Settings->BiomeSet && BiomeMap.Num() == Heightfield.Heights.Num())
	{
		const TArray<FWorldGenBiomeRule>& Rules = Settings->BiomeSet->Biomes;
		TArray<FColor> Pixels;
		Pixels.SetNumUninitialized(BiomeMap.Num());
		for (int32 i = 0; i < BiomeMap.Num(); ++i)
		{
			Pixels[i] = Rules.IsValidIndex(BiomeMap[i]) ? Rules[BiomeMap[i]].DebugColor : FColor::Magenta;
		}
		FWorldGenDebugImage::SaveColor(Heightfield.SizeX, Heightfield.SizeY, Pixels, Dir / TEXT("5_Biome.png"));
	}

	UE_LOG(LogWorldGen, Log, TEXT("WorldGen: debug maps in %s"), *Dir);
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

		// Quick look without importing a Landscape.
		const FString PngPath = FPaths::ChangeExtension(FilePath, TEXT("png"));
		if (FWorldGenDebugImage::SaveGray(Heightfield, PngPath))
		{
			UE_LOG(LogWorldGen, Log, TEXT("WorldGen: preview %s"), *PngPath);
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
