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
 * M1 only checks the plumbing: seeds per stage and a placeholder heightmap export.
 * Later milestones add: Terrain (M2), Biome (M3), Scatter via PCG (M4), Roads + Landmarks (M5).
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

	/** Writes the last heightfield to Saved/WorldGen/Height_<Seed>.r16 for Landscape import. */
	UFUNCTION(CallInEditor, Category = "WorldGen")
	void ExportHeightmap();

private:
	void LogStageSeeds() const;

	FWorldGenHeightfield Heightfield;
};
