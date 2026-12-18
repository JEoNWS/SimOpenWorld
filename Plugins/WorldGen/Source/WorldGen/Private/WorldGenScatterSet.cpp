#include "WorldGenScatterSet.h"
#include "Engine/StaticMesh.h"

namespace
{
	FWorldGenScatterEntry MakeEntry(const TCHAR* Name, const TCHAR* Biome, const TCHAR* MeshPath, float Density,
		float ScaleMin, float ScaleMax, float MaxSlope, float AlignToNormal)
	{
		FWorldGenScatterEntry Entry;
		Entry.Name = Name;
		Entry.Biome = Biome;
		Entry.Mesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(MeshPath));
		Entry.Density = Density;
		Entry.ScaleRange = FFloatInterval(ScaleMin, ScaleMax);
		Entry.SlopeRange = FFloatInterval(0.f, MaxSlope);
		Entry.AlignToNormal = AlignToNormal;
		return Entry;
	}

	// Engine basic shapes are 1 m (100 uu) in size, pivot in the middle.
	const TCHAR* Cone = TEXT("/Engine/BasicShapes/Cone.Cone");
	const TCHAR* Sphere = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* Cube = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* Cylinder = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
}

UWorldGenScatterSet::UWorldGenScatterSet()
{
	// Forest: dense trees, some bushes.
	Entries.Add(MakeEntry(TEXT("Tree"), TEXT("Forest"), Cone, 0.5f, 3.f, 6.f, 30.f, 0.f));
	Entries.Add(MakeEntry(TEXT("Bush"), TEXT("Forest"), Sphere, 0.2f, 0.8f, 1.5f, 30.f, 0.3f));

	// Grassland: mostly open, a lone tree here and there. Open ground keeps the view clear.
	Entries.Add(MakeEntry(TEXT("LoneTree"), TEXT("Grassland"), Cone, 0.02f, 4.f, 7.f, 20.f, 0.f));
	Entries.Add(MakeEntry(TEXT("Bush"), TEXT("Grassland"), Sphere, 0.05f, 0.6f, 1.2f, 25.f, 0.3f));

	// Wetland: reeds.
	Entries.Add(MakeEntry(TEXT("Reed"), TEXT("Wetland"), Cylinder, 0.4f, 0.3f, 0.6f, 10.f, 0.f));

	// Rock and snow: boulders lying along the slope.
	Entries.Add(MakeEntry(TEXT("Boulder"), TEXT("Rock"), Cube, 0.3f, 1.f, 3.f, 90.f, 1.f));
	Entries.Add(MakeEntry(TEXT("Boulder"), TEXT("Snow"), Cube, 0.05f, 1.f, 2.f, 90.f, 1.f));
}
