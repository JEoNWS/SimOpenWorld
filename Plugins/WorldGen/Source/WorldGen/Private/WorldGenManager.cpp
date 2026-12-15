#include "WorldGenManager.h"
#include "WorldGenModule.h"
#include "WorldGenRandom.h"
#include "WorldGenSettings.h"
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

	const double StartTime = FPlatformTime::Seconds();
	LogStageSeeds();

	// M1 placeholder: a gentle dome so the export -> Landscape import path can be tested.
	// M2 replaces this with the noise terrain stage.
	const int32 N = Settings->HeightmapResolution;
	Heightfield.Init(N, N);
	const float Center = (N - 1) * 0.5f;
	for (int32 Y = 0; Y < N; ++Y)
	{
		for (int32 X = 0; X < N; ++X)
		{
			const float Dist01 = FMath::Clamp(FVector2f(X - Center, Y - Center).Size() / Center, 0.f, 1.f);
			Heightfield.Set(X, Y, FMath::Lerp(200.f, 0.f, Dist01 * Dist01));
		}
	}

	UE_LOG(LogWorldGen, Log, TEXT("WorldGen: seed %d, %dx%d (%.0f m), done in %.2f s"),
		Settings->WorldSeed, N, N, Settings->GetWorldSizeMeters(), FPlatformTime::Seconds() - StartTime);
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
