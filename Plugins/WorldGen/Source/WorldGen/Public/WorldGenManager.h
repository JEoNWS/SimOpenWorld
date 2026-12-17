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
 * Later milestones add: Biome (M3), Scatter via PCG (M4), Roads + Landmarks (M5).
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

private:
	void LogStageSeeds() const;

	FWorldGenHeightfield Heightfield;
};
