#include "WorldGenAnalysis.h"

#include "JsonUtils/RapidJsonUtils.h"

void FWorldGenAnalysis::ComputeSlope(const FWorldGenHeightfield& Height, float MetersPerVertex, FWorldGenHeightfield& OutSlopeDegrees)
{
	OutSlopeDegrees.Init(Height.SizeX, Height.SizeY);
	
	for (int y = 0; y < Height.SizeY; y++)
	{
		for (int x = 0; x < Height.SizeX; x++)
		{
			bool hasLeft = 0 < x;
			bool hasRight = x < Height.SizeX - 1;
			bool hasTop = 0 < y;
			bool hasBottom = y < Height.SizeY - 1;
			
			float LH = hasLeft ? Height.Get(x - 1, y) : Height.Get(x, y);
			float RH = hasRight ? Height.Get(x + 1, y) : Height.Get(x, y);
			float TH = hasTop ? Height.Get(x, y - 1) : Height.Get(x, y);
			float BH = hasBottom ? Height.Get(x, y + 1) : Height.Get(x, y);
			
			float disX = hasLeft && hasRight ? (MetersPerVertex * 2) : MetersPerVertex;
			float disY = hasTop && hasBottom ? (MetersPerVertex * 2) : MetersPerVertex;
			float slopeX = (RH - LH) / disX;
			float slopeY = (BH - TH) / disY;
			
			float grad = FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(slopeX * slopeX + slopeY * slopeY)));
			OutSlopeDegrees.Set(x, y, grad);
		}
	}
}

void FWorldGenAnalysis::ComputeFlow(const FWorldGenHeightfield& Height, FWorldGenHeightfield& OutFlow)
{
	OutFlow.Init(Height.SizeX, Height.SizeY, 1.f);
	
	TArray<int> index;
	index.Init(0, Height.SizeX * Height.SizeY);
	for (int y = 0; y < Height.SizeY; y++)
	{
		for (int x = 0; x < Height.SizeX; x++)
		{
			index[y * Height.SizeX + x] = Height.Index(x, y);
		}
	}
	index.Sort([&Height](int32 A, int32 B)
	{
		return Height.Get(A % Height.SizeX, A / Height.SizeX) > Height.Get(B % Height.SizeX, B / Height.SizeX);
	});

	for (int i : index)
	{
		int x = i % Height.SizeX;
		int y = i / Height.SizeX;
		int nx = x;
		int ny = y;
		float maxSlope = 0;
		float curHeight = Height.Get(x, y);
		
		for (int ty = -1; ty <= 1; ty++)
		{
			if (y + ty < 0 || y + ty >= Height.SizeY)
				continue;
			
			for (int tx = -1; tx <= 1; tx++)
			{
				if (tx == 0 && ty == 0)
					continue;
				if (x + tx < 0 || x + tx >= Height.SizeX)
					continue;
				
				float dist = FMath::Sqrt(static_cast<float>(tx * tx + ty * ty));
				float slope = (Height.Get(x + tx, y + ty) - curHeight) / dist;
				if (slope < maxSlope)
				{
					maxSlope = slope;
					nx = x + tx;
					ny = y + ty;
				}
			}
		}
		if (x == nx && y == ny)
			continue;
		
		float amount = OutFlow.Get(nx, ny);
		OutFlow.Set(nx, ny, amount + OutFlow.Get(x, y));
	}
}

void FWorldGenAnalysis::BoxBlur(FWorldGenHeightfield& Field, int32 Radius)
{
	// TODO(우석) #3
	FWorldGenHeightfield temp = Field;
	for (int y = 0; y < Field.SizeY; y++)
	{
		for (int x = 0; x < Field.SizeX; x++)
		{
			int count = 0;
			float sum = 0;
			for (int dx = -Radius; dx <= Radius; dx++)
			{
				if (x + dx < 0 || x + dx >= Field.SizeX)
					continue;
				sum += Field.Get(x + dx, y);
				count++;
			}
			temp.Set(x, y, sum / count);
		}
	}
	for (int y = 0; y < Field.SizeY; y++)
	{
		for (int x = 0; x < Field.SizeX; x++)
		{
			int count = 0;
			float sum = 0;
			for (int dy = -Radius; dy <= Radius; dy++)
			{
				if (y + dy < 0 || y + dy >= Field.SizeY)
					continue;
				sum += temp.Get(x, y + dy);
				count++;
			}
			Field.Set(x, y, sum / count);
		}
	}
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
