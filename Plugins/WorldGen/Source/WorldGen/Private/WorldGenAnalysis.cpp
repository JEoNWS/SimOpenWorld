#include "WorldGenAnalysis.h"

void FWorldGenAnalysis::ComputeSlope(const FWorldGenHeightfield& Height, float MetersPerVertex, FWorldGenHeightfield& OutSlopeDegrees)
{
	OutSlopeDegrees.Init(Height.SizeX, Height.SizeY);
	// TODO(우석) #1
}

void FWorldGenAnalysis::ComputeFlow(const FWorldGenHeightfield& Height, FWorldGenHeightfield& OutFlow)
{
	OutFlow.Init(Height.SizeX, Height.SizeY, 1.f);
	// TODO(우석) #2
}

void FWorldGenAnalysis::BoxBlur(FWorldGenHeightfield& Field, int32 Radius)
{
	// TODO(우석) #3
}

void FWorldGenAnalysis::ComputeMoisture(const FWorldGenHeightfield& Flow, int32 BlurRadius, FWorldGenHeightfield& OutMoisture)
{
	OutMoisture.Init(Flow.SizeX, Flow.SizeY);

	float MinF, MaxF;
	Flow.GetMinMax(MinF, MaxF);
	const float InvLogMax = MaxF > 1.f ? 1.f / FMath::Loge(MaxF) : 0.f;

	for (int32 i = 0; i < Flow.Heights.Num(); ++i)
	{
		// Flow is at least 1, so log is at least 0. The biggest river becomes 1.
		OutMoisture.Heights[i] = FMath::Clamp(FMath::Loge(FMath::Max(Flow.Heights[i], 1.f)) * InvLogMax, 0.f, 1.f);
	}

	// Water soaks into the ground around a river, not only the river line itself.
	BoxBlur(OutMoisture, BlurRadius);

	// Re-stretch so the wettest blurred cell is 1 again.
	float MinM, MaxM;
	OutMoisture.GetMinMax(MinM, MaxM);
	if (MaxM > MinM)
	{
		for (float& M : OutMoisture.Heights)
		{
			M = (M - MinM) / (MaxM - MinM);
		}
	}
}

void FWorldGenAnalysis::ComputeTemperature(const FWorldGenHeightfield& Height, float SeaLevelC, float LapseRateCPer1000m,
	FWorldGenHeightfield& OutTemperatureC)
{
	OutTemperatureC.Init(Height.SizeX, Height.SizeY);
	for (int32 i = 0; i < Height.Heights.Num(); ++i)
	{
		OutTemperatureC.Heights[i] = SeaLevelC - LapseRateCPer1000m * Height.Heights[i] / 1000.f;
	}
}
