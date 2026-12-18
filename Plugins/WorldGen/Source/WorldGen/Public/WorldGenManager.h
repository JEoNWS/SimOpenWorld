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
 * M4: Biome edge weights for scatter. The PCG nodes "WorldGen Biome Sample" and "WorldGen Scatter" read the maps from here.
 * Later milestones add: Roads + Landmarks (M5).
 *
 * The grid lines up with the Landscape when this actor has the same X and Y location as the Landscape
 * (cell (0,0) = the Landscape's first vertex) and the Landscape's X/Y scale is MetersPerVertex * 100.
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

	/** Writes the M3/M4 maps as PNG in Saved/WorldGen/Debug_<Seed>/ (Slope, Flow, Moisture, Temperature, Biome, scatter weights). */
	UFUNCTION(CallInEditor, Category = "WorldGen")
	void ExportDebugMaps();

	// ---- Read-only access for the PCG nodes (M4) ----

	/** The manager that ran Generate most recently (this editor session), or null. The PCG nodes use this one. */
	static AWorldGenManager* GetLastGenerated();

	/** True after Generate ran with a BiomeSet and a ScatterSet. The maps live in memory only: after restarting the editor, press Generate again. */
	bool HasScatterData() const;

	const UWorldGenSettings* GetSettings() const { return Settings; }
	FVector GetGridOrigin() const { return GetActorLocation(); }
	int32 GetScatterSeed() const { return ScatterSeed; }
	const FWorldGenHeightfield& GetHeightfield() const { return Heightfield; }
	const FWorldGenHeightfield& GetSlopeMap() const { return SlopeMap; }
	const FWorldGenHeightfield& GetMoistureMap() const { return MoistureMap; }
	const TArray<uint8>& GetBiomeMap() const { return BiomeMap; }
	/** Edge-fade weight of one biome (0..1), or null if no scatter entry uses that biome. */
	const FWorldGenHeightfield* GetBiomeWeight(int32 Biome) const;
	/** For each ScatterSet entry, the index of its biome (INDEX_NONE if the name matched no biome). */
	const TArray<int32>& GetEntryBiomes() const { return EntryBiomes; }

private:
	void LogStageSeeds() const;
	void RunBiomeStage();
	void RunScatterPrep();

	FWorldGenHeightfield Heightfield;
	FWorldGenHeightfield SlopeMap;
	FWorldGenHeightfield FlowMap;
	FWorldGenHeightfield MoistureMap;
	FWorldGenHeightfield TemperatureMap;
	TArray<uint8> BiomeMap;

	// M4
	TArray<FWorldGenHeightfield> BiomeWeights;   // one per biome; empty grid for biomes without scatter entries
	TArray<int32> EntryBiomes;
	int32 ScatterSeed = 0;
};
