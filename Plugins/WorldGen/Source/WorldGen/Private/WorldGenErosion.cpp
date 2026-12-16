#include "WorldGenErosion.h"
#include "WorldGenHeightfield.h"
#include "WorldGenRandom.h"
#include "WorldGenSettings.h"

void FWorldGenErosion::ApplyThermal(FWorldGenHeightfield& Field, const FWorldGenThermalSettings& Settings, float MetersPerVertex)
{
	TArray<float> d;
	d.Init(0, Field.SizeX * Field.SizeY);
	float anchor = FMath::DegreesToRadians(Settings.TalusAngleDegrees) * MetersPerVertex;
	for (int i = 0; i < Settings.Iterations; i++)
	{
		for (int y = 0; y < Field.SizeY; y++)
			for (int x = 0; x < Field.SizeX; x++)
			{
				if (0 < x)
				{
					float d1 = Field.Get(x, y) - Field.Get(x - 1, y);
					float over = d1 - anchor;
					if (0 < over)
					{
						d[Field.Index(x - 1, y)] += over * Settings.Strength / 2;
						d[Field.Index(x, y)] -= over * Settings.Strength / 2;
					}
				}
				if (0 < y)
				{
					float d2 = Field.Get(x, y) - Field.Get(x, y - 1);
					float over = d2 - anchor;
					if (0 < over)
					{
						d[Field.Index(x, y - 1)] += over * Settings.Strength / 2;
						d[Field.Index(x, y)] -= over * Settings.Strength / 2;
					}
				}
				if (x < Field.SizeX - 1)
				{
					float d3 = Field.Get(x, y) - Field.Get(x + 1, y);
					float over = d3 - anchor;
					if (0 < over)
					{
						d[Field.Index(x + 1, y)] += over * Settings.Strength / 2;
						d[Field.Index(x, y)] -= over * Settings.Strength / 2;
					}
				}
				if (y < Field.SizeY - 1)
				{
					float d4 = Field.Get(x, y) - Field.Get(x, y + 1);
					float over = d4 - anchor;
					if (0 < over)
					{
						d[Field.Index(x, y + 1)] += over * Settings.Strength / 2;
						d[Field.Index(x, y)] -= over * Settings.Strength / 2;
					}
				}
			}
		for (int32 y = 0; y < Field.SizeY; y++)
			for (int32 x = 0; x < Field.SizeX; x++)
			{
				Field.Set(x, y, Field.Get(x,y) + d[y * Field.SizeX + x]);
				d[y * Field.SizeX + x] = 0;
			}
	}
}

void FWorldGenErosion::HeightAndGradient(const FWorldGenHeightfield& Field, float X, float Y, float& OutHeight, FVector2f& OutGradient)
{
	// TODO(우석) #7
	int X0 = FMath::FloorToInt(X);
	int Y0 = FMath::FloorToInt(Y);
	float tx = X - X0;
	float ty = Y - Y0;
	
	float H00 = Field.Get(X0, Y0);
	float H10 = Field.Get(X0 + 1, Y0);
	float H01 = Field.Get(X0, Y0 + 1);
	float H11 = Field.Get(X0 + 1, Y0 + 1);
	
	float gradX = FMath::Lerp(H10 - H00, H11 - H01, ty);
	float gradY = FMath::Lerp(H01 - H00, H11 - H10, tx);
	
	float top = FMath::Lerp(H00, H10, tx);
	float bottom = FMath::Lerp(H01, H11, tx);
	
	OutHeight = FMath::Lerp(top, bottom, ty);
	OutGradient = FVector2f(gradX, gradY);
}

void FWorldGenErosion::ApplyHydraulic(FWorldGenHeightfield& Field, const FWorldGenHydraulicSettings& Settings, int32 WorldSeed)
{
	// TODO(우석) #8
	// Start with: FRandomStream Stream = FWorldGenRandom::MakeStream(WorldSeed, EWorldGenStage::Erosion);
	FRandomStream stream = FWorldGenRandom::MakeStream(WorldSeed, EWorldGenStage::Erosion);
	
	for (int i = 0; i < Settings.NumDroplets; i++)
	{
		float x = stream.FRandRange(0, Field.SizeX - 1.001f);
		float y = stream.FRandRange(0, Field.SizeY - 1.001f);
		FVector2f prevDirection = FVector2f();
		float height;
		FVector2f gradient;
		float cap;
		float sediment = 0.0f;
		float speed = Settings.InitialSpeed;
		float water = Settings.InitialWater;

		for (int j = 0; j < Settings.MaxLifetime; j++)
		{
			HeightAndGradient(Field, x, y, height, gradient);
			FVector2f direction = prevDirection * Settings.Inertia - gradient * (1 - Settings.Inertia);
			direction.Normalize();
	
			if (direction.IsZero())
				break;
	
			float nx = x + direction.X;
			float ny = y + direction.Y;
		
			if (nx < 0 || nx >= Field.SizeX - 1 || ny < 0 || ny >= Field.SizeY - 1)
				break;

			int X0 = FMath::FloorToInt(x);
			int Y0 = FMath::FloorToInt(y);
			float tx = x - X0;
			float ty = y - Y0;;
			
			float H00 = Field.Get(X0, Y0);
			float H10 = Field.Get(X0 + 1, Y0);
			float H01 = Field.Get(X0, Y0 + 1);
			float H11 = Field.Get(X0 + 1, Y0 + 1);
			
			float top = FMath::Lerp(H00, H10, tx);
			float bottom = FMath::Lerp(H01, H11, ty);
	
			float nh = FMath::Lerp(top, bottom, ty);
			float dh = nh - height;
		
			cap = FMath::Max(-dh * Settings.InitialSpeed * speed * water, Settings.MinSedimentCapacity);
		
			if (dh > 0)
			{
				float deposit = FMath::Min(dh, sediment);
			
				Field.Set(X0, Y0, H00 + deposit * ((1 - tx) * (1 - ty)));
				Field.Set(X0 + 1, Y0, H10 + deposit * (tx * (1 - ty)));
				Field.Set(X0, Y0 + 1, H01 + deposit * ((1 - tx) * ty));
				Field.Set(X0 + 1, Y0 + 1, H11 + deposit * (tx * ty));
				
				sediment -= deposit;
			}
			else if (sediment > cap)
			{
				float deposit = (sediment - cap) * Settings.DepositSpeed;
			
				Field.Set(X0, Y0, H00 + deposit * ((1 - tx) * (1 - ty)));
				Field.Set(X0 + 1, Y0, H10 + deposit * (tx * (1 - ty)));
				Field.Set(X0, Y0 + 1, H01 + deposit * ((1 - tx) * ty));
				Field.Set(X0 + 1, Y0 + 1, H11 + deposit * (tx * ty));
				
				sediment -= deposit;
			}
			else
			{
				float amount = FMath::Min((cap - sediment) * Settings.ErodeSpeed, -dh);
				
				Field.Set(X0, Y0, H00 - amount * ((1 - tx) * (1 - ty)));
				Field.Set(X0 + 1, Y0, H10 - amount * (tx * (1 - ty)));
				Field.Set(X0, Y0 + 1, H01 - amount * ((1 - tx) * ty));
				Field.Set(X0 + 1, Y0 + 1, H11 - amount * (tx * ty));
				
				sediment += amount;
			}
		
			prevDirection = direction;
			x = nx;
			y = ny;
			speed = sqrt(FMath::Max(speed * speed + dh * Settings.Gravity, 0));
			water *= (1 - Settings.EvaporateSpeed);
		}
	}
}
