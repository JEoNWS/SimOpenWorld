#include "WorldGenPCGNodes.h"
#include "WorldGenManager.h"
#include "WorldGenModule.h"
#include "WorldGenScatter.h"
#include "WorldGenScatterSet.h"
#include "WorldGenBiomeSet.h"
#include "WorldGenSettings.h"

#include "PCGContext.h"
#include "PCGElement.h"
#include "PCGPin.h"
#include "Data/PCGBasePointData.h"
#include "Metadata/PCGMetadata.h"
#include "Metadata/PCGMetadataAttributeTpl.h"

// Written against the PCG point API of UE 5.6+ (UPCGBasePointData and value ranges) without an engine to compile on.
// If the build fails in this file, paste the error and Claude fixes it: nothing here is part of the assignment.

#define LOCTEXT_NAMESPACE "WorldGenPCGNodes"

namespace WorldGenPCG
{
	/** Finds the manager and checks it has maps. Logs why not. */
	const AWorldGenManager* GetManager()
	{
		const AWorldGenManager* Manager = AWorldGenManager::GetLastGenerated();
		if (!Manager || !Manager->HasScatterData())
		{
			UE_LOG(LogWorldGen, Warning, TEXT("WorldGen PCG: press Generate on the WorldGenManager first (it needs a BiomeSet and a ScatterSet)."));
			return nullptr;
		}
		return Manager;
	}

	/**
	 * Runs Visit on a full copy of every point input. Visit may change the copy's ranges.
	 * The copy keeps every attribute of the input, so nodes after this one still see them.
	 */
	template <typename VisitFn>
	void ForEachPointInput(FPCGContext* Context, VisitFn&& Visit)
	{
		const TArray<FPCGTaggedData> Inputs = Context->InputData.GetInputsByPin(PCGPinConstants::DefaultInputLabel);
		TArray<FPCGTaggedData>& Outputs = Context->OutputData.TaggedData;

		for (const FPCGTaggedData& Input : Inputs)
		{
			const UPCGBasePointData* InPoints = Cast<const UPCGBasePointData>(Input.Data);
			if (!InPoints)
			{
				UE_LOG(LogWorldGen, Warning, TEXT("WorldGen PCG: input is not point data (put a Surface Sampler before this node)."));
				continue;
			}

			const int32 Num = InPoints->GetNumPoints();
			UPCGBasePointData* OutPoints = FPCGContext::NewPointData_AnyThread(Context);
			OutPoints->InitializeFromData(InPoints);
			OutPoints->SetNumPoints(Num);
			OutPoints->AllocateProperties(InPoints->GetAllocatedProperties()
				| EPCGPointNativeProperties::Transform
				| EPCGPointNativeProperties::Density
				| EPCGPointNativeProperties::Color
				| EPCGPointNativeProperties::MetadataEntry);
			InPoints->CopyPointsTo(OutPoints, 0, 0, Num);

			Visit(OutPoints);

			FPCGTaggedData& Output = Outputs.Add_GetRef(Input);
			Output.Data = OutPoints;
		}
	}

	FVector4 Gray(float V)
	{
		V = FMath::Clamp(V, 0.f, 1.f);
		return FVector4(V, V, V, 1.f);
	}

	FVector4 BiomeColor(const UWorldGenSettings* Settings, int32 Biome)
	{
		const TArray<FWorldGenBiomeRule>& Rules = Settings->BiomeSet->Biomes;
		return Rules.IsValidIndex(Biome) ? FVector4(FLinearColor(Rules[Biome].DebugColor)) : FVector4(1.f, 0.f, 1.f, 1.f);
	}
}

// ---------------------------------------------------------------------------------------------
// WorldGen Biome Sample
// ---------------------------------------------------------------------------------------------

class FWorldGenBiomeSampleElement : public IPCGElement
{
public:
	virtual bool IsCacheable(const UPCGSettings* InSettings) const override { return false; }
	virtual bool CanExecuteOnlyOnMainThread(FPCGContext* Context) const override { return true; }

protected:
	virtual bool ExecuteInternal(FPCGContext* Context) const override
	{
		const UWorldGenBiomeSampleSettings* NodeSettings = Context->GetInputSettings<UWorldGenBiomeSampleSettings>();
		check(NodeSettings);
		const AWorldGenManager* Manager = WorldGenPCG::GetManager();
		if (!Manager)
		{
			return true;
		}

		const UWorldGenSettings* Settings = Manager->GetSettings();
		const FWorldGenHeightfield& Height = Manager->GetHeightfield();
		const FVector Origin = Manager->GetGridOrigin();

		WorldGenPCG::ForEachPointInput(Context, [&](UPCGBasePointData* Points)
		{
			const TConstPCGValueRange<FTransform> Transforms = Points->GetConstTransformValueRange();
			TPCGValueRange<FVector4> Colors = Points->GetColorValueRange();
			TPCGValueRange<float> Densities = Points->GetDensityValueRange();

			for (int32 i = 0; i < Points->GetNumPoints(); ++i)
			{
				FIntPoint Cell;
				if (!FWorldGenScatter::WorldToCell(Transforms[i].GetLocation(), Origin, Settings->MetersPerVertex, Height.SizeX, Height.SizeY, Cell))
				{
					Densities[i] = 0.f;
					Colors[i] = FVector4(1.f, 0.f, 1.f, 1.f);   // magenta = outside the grid
					continue;
				}

				const int32 Idx = Height.Index(Cell.X, Cell.Y);
				const int32 Biome = Manager->GetBiomeMap()[Idx];
				switch (NodeSettings->View)
				{
				case EWorldGenPCGDebugView::Biome:
					Colors[i] = WorldGenPCG::BiomeColor(Settings, Biome);
					break;
				case EWorldGenPCGDebugView::Slope:
					Colors[i] = WorldGenPCG::Gray(Manager->GetSlopeMap().Heights[Idx] / 60.f);
					break;
				case EWorldGenPCGDebugView::Moisture:
					Colors[i] = WorldGenPCG::Gray(Manager->GetMoistureMap().Heights[Idx]);
					break;
				case EWorldGenPCGDebugView::EdgeWeight:
				{
					const FWorldGenHeightfield* Weight = Manager->GetBiomeWeight(Biome);
					Colors[i] = Weight ? WorldGenPCG::Gray(Weight->Heights[Idx]) : FVector4(0.f, 0.f, 0.5f, 1.f);  // dark blue = no entries for this biome
					break;
				}
				}
				Densities[i] = 1.f;
			}
		});
		return true;
	}
};

#if WITH_EDITOR
FText UWorldGenBiomeSampleSettings::GetDefaultNodeTitle() const
{
	return LOCTEXT("BiomeSampleTitle", "WorldGen Biome Sample");
}
#endif

FPCGElementPtr UWorldGenBiomeSampleSettings::CreateElement() const
{
	return MakeShared<FWorldGenBiomeSampleElement>();
}

// ---------------------------------------------------------------------------------------------
// WorldGen Scatter
// ---------------------------------------------------------------------------------------------

class FWorldGenScatterElement : public IPCGElement
{
public:
	virtual bool IsCacheable(const UPCGSettings* InSettings) const override { return false; }
	virtual bool CanExecuteOnlyOnMainThread(FPCGContext* Context) const override { return true; }

protected:
	virtual bool ExecuteInternal(FPCGContext* Context) const override
	{
		const UWorldGenScatterSettings* NodeSettings = Context->GetInputSettings<UWorldGenScatterSettings>();
		check(NodeSettings);
		const AWorldGenManager* Manager = WorldGenPCG::GetManager();
		if (!Manager)
		{
			return true;
		}

		const UWorldGenSettings* Settings = Manager->GetSettings();
		const TArray<FWorldGenScatterEntry>& Entries = Settings->ScatterSet->Entries;
		const TArray<int32>& EntryBiomes = Manager->GetEntryBiomes();
		const FWorldGenHeightfield& Height = Manager->GetHeightfield();
		const FVector Origin = Manager->GetGridOrigin();
		const int32 Seed = Manager->GetScatterSeed();

		TArray<int32> PerEntryCount;
		PerEntryCount.Init(0, Entries.Num());
		int32 Total = 0;

		WorldGenPCG::ForEachPointInput(Context, [&](UPCGBasePointData* Points)
		{
			TPCGValueRange<FTransform> Transforms = Points->GetTransformValueRange();
			TPCGValueRange<float> Densities = Points->GetDensityValueRange();
			TPCGValueRange<FVector4> Colors = Points->GetColorValueRange();
			TPCGValueRange<int64> MetadataEntries = Points->GetMetadataEntryValueRange();

			UPCGMetadata* Metadata = Points->MutableMetadata();
			FPCGMetadataAttribute<FSoftObjectPath>* MeshAttr = Metadata->FindOrCreateAttribute<FSoftObjectPath>(
				NodeSettings->MeshAttribute, FSoftObjectPath(), /*bAllowsInterpolation=*/false, /*bOverrideParent=*/true);

			for (int32 i = 0; i < Points->GetNumPoints(); ++i)
			{
				Densities[i] = 0.f;
				++Total;

				const FVector Location = Transforms[i].GetLocation();
				FIntPoint Cell;
				if (!FWorldGenScatter::WorldToCell(Location, Origin, Settings->MetersPerVertex, Height.SizeX, Height.SizeY, Cell))
				{
					continue;
				}

				const int32 Idx = Height.Index(Cell.X, Cell.Y);
				const int32 Biome = Manager->GetBiomeMap()[Idx];
				const FWorldGenHeightfield* Weight = Manager->GetBiomeWeight(Biome);
				if (!Weight)
				{
					continue;   // no entries for this biome
				}

				// Salt 0 decides which entry; 1 and 2 are the yaw and the scale. Independent rolls for the same point.
				const float Roll = FWorldGenScatter::Random01(Seed, Location, 0);
				const int32 EntryIndex = FWorldGenScatter::PickEntry(Entries, EntryBiomes, Biome,
					Manager->GetSlopeMap().Heights[Idx], Weight->Heights[Idx], Roll);
				if (!Entries.IsValidIndex(EntryIndex))
				{
					continue;
				}

				const FWorldGenScatterEntry& Entry = Entries[EntryIndex];
				const FVector Normal = FWorldGenScatter::NormalAt(Height, Cell.X, Cell.Y, Settings->MetersPerVertex);
				Transforms[i] = FWorldGenScatter::MakeTransform(Location, Normal, Entry,
					FWorldGenScatter::Random01(Seed, Location, 1), FWorldGenScatter::Random01(Seed, Location, 2));
				Densities[i] = 1.f;
				if (NodeSettings->bColorByBiome)
				{
					Colors[i] = WorldGenPCG::BiomeColor(Settings, Biome);
				}

				Metadata->InitializeOnSet(MetadataEntries[i]);
				MeshAttr->SetValue(MetadataEntries[i], Entry.Mesh.ToSoftObjectPath());
				++PerEntryCount[EntryIndex];
			}
		});

		// Same idea as the biome percentages in M3: numbers first, pictures second.
		int32 Kept = 0;
		for (int32 i = 0; i < Entries.Num(); ++i)
		{
			Kept += PerEntryCount[i];
			if (PerEntryCount[i] > 0)
			{
				UE_LOG(LogWorldGen, Log, TEXT("  Scatter %-10s (%s) %d"), *Entries[i].Name.ToString(), *Entries[i].Biome.ToString(), PerEntryCount[i]);
			}
		}
		UE_LOG(LogWorldGen, Log, TEXT("WorldGen Scatter: kept %d of %d points"), Kept, Total);
		return true;
	}
};

#if WITH_EDITOR
FText UWorldGenScatterSettings::GetDefaultNodeTitle() const
{
	return LOCTEXT("ScatterTitle", "WorldGen Scatter");
}
#endif

FPCGElementPtr UWorldGenScatterSettings::CreateElement() const
{
	return MakeShared<FWorldGenScatterElement>();
}

#undef LOCTEXT_NAMESPACE
