#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WorldGenHeightfield.h"
#include "WorldGenManager.generated.h"

class UWorldGenSettings;

/**
 * Entry point placed in the level. Runs the pipeline in the editor; results are saved with the level
 * (no runtime generation).
 *
 * M2: Terrain (noise) -> Thermal erosion -> Hydraulic erosion.
 * M3: Slope, Flow, Moisture, Temperature -> Biome map.
 * Later milestones add: Scatter via PCG (M4), Roads + Landmarks (M5).
 */
UCLASS()
class WORLDGEN_API AWorldGenManager : public AActor
{
	GENERATED_BODY()

public:
	AWorldGenManager();

	UPROPERTY(EditAnywhere, Category = "WorldGen")
	TObjectPtr<UWorldGenSettings> Settings;

	/** Runs every stage in order from the current settings. */
	UFUNCTION(CallInEditor, Category = "WorldGen")
	void Generate();

	/** Writes Saved/WorldGen/Height_<Seed>.r16 for Landscape import, plus a .png preview. */
	UFUNCTION(CallInEditor, Category = "WorldGen")
	void ExportHeightmap();

	/** Writes every M3 map as a PNG in Saved/WorldGen/Debug_<Seed>/ (Slope, Flow, Moisture, Temperature, Biome). */
	UFUNCTION(CallInEditor, Category = "WorldGen")
	void ExportDebugMaps();

private:
	void LogStageSeeds() const;
	void RunBiomeStage();

	FWorldGenHeightfield Heightfield;
	FWorldGenHeightfield SlopeMap;
	FWorldGenHeightfield FlowMap;
	FWorldGenHeightfield MoistureMap;
	FWorldGenHeightfield TemperatureMap;
	TArray<uint8> BiomeMap;
};
