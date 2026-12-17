#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WorldGenBiomeSet.generated.h"

/**
 * One biome = a set of ranges. A cell belongs to this biome when its height, slope, moisture
 * and temperature are all inside the ranges (both ends included).
 * When several biomes fit, the higher Priority wins.
 */
USTRUCT(BlueprintType)
struct FWorldGenBiomeRule
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	FName Name = TEXT("Biome");

	/** Color in the debug biome map. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	FColor DebugColor = FColor::White;

	/** Higher wins when several biomes match. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	int32 Priority = 0;

	/** Meters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	FFloatInterval HeightRange = FFloatInterval(-100000.f, 100000.f);

	/** Degrees, 0 = flat, 90 = wall. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	FFloatInterval SlopeRange = FFloatInterval(0.f, 90.f);

	/** 0 = dry, 1 = wettest place on the map. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	FFloatInterval MoistureRange = FFloatInterval(0.f, 1.f);

	/** Degrees Celsius. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biome")
	FFloatInterval TemperatureRange = FFloatInterval(-100.f, 100.f);
};

/**
 * The biome table. Entry 0 is the fallback for cells no rule matches.
 * A new asset starts with five sample biomes so there is something to see right away.
 */
UCLASS(BlueprintType)
class WORLDGEN_API UWorldGenBiomeSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UWorldGenBiomeSet();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Biomes")
	TArray<FWorldGenBiomeRule> Biomes;
};
