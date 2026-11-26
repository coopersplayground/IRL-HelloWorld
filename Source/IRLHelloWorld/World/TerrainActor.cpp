#include "World/TerrainActor.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"

ATerrainActor::ATerrainActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true; // actor replicates; mesh is generated locally per side

	ProcMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ProcMesh"));
	RootComponent = ProcMesh;
	ProcMesh->bUseAsyncCooking = false; // collision must exist before nodes sample ground

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMat.Succeeded())
	{
		BaseMaterial = BaseMat.Object;
	}
}

void ATerrainActor::BeginPlay()
{
	Super::BeginPlay();
	Generate();
}

float ATerrainActor::HeightAt(int32 X, int32 Y) const
{
	const float CX = Cells * 0.5f;
	const float CY = Cells * 0.5f;
	const float U = (X - CX) / CX;   // -1..1
	const float V = (Y - CY) / CY;

	// Octaved Perlin → rolling hills
	float H =
		FMath::PerlinNoise2D(FVector2D(X * NoiseScale * 1.f,  Y * NoiseScale * 1.f)) * 1.0f +
		FMath::PerlinNoise2D(FVector2D(X * NoiseScale * 3.f,  Y * NoiseScale * 3.f)) * 0.4f +
		FMath::PerlinNoise2D(FVector2D(X * NoiseScale * 9.f,  Y * NoiseScale * 9.f)) * 0.15f;
	H = (H + 1.f) * 0.5f; // → 0..1

	// Radial falloff → island sinking to the grid floor at the edges
	const float R = FMath::Sqrt(U * U + V * V);
	const float Falloff = FMath::Clamp(1.f - FMath::SmoothStep(0.55f, 0.95f, R), 0.f, 1.f);

	// Flatten a 25m spawn pad at the center
	const float SpawnPad = FMath::Clamp(FMath::SmoothStep(0.08f, 0.2f, R), 0.f, 1.f);

	// +150 lifts the island above the template's flat grid floor (no z-fight);
	// the -900 edge sink dips the shoreline below that floor for a natural coast
	return H * MaxHeight * Falloff * SpawnPad + 150.f * Falloff - (1.f - Falloff) * 900.f;
}

void ATerrainActor::Generate()
{
	const int32 VertsPerSide = Cells + 1;
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;

	Vertices.SetNumUninitialized(VertsPerSide * VertsPerSide);
	Normals.SetNumUninitialized(VertsPerSide * VertsPerSide);
	UVs.SetNumUninitialized(VertsPerSide * VertsPerSide);

	const float Half = Cells * CellSize * 0.5f;

	for (int32 Y = 0; Y <= Cells; ++Y)
	{
		for (int32 X = 0; X <= Cells; ++X)
		{
			const int32 I = Y * VertsPerSide + X;
			Vertices[I] = FVector(X * CellSize - Half, Y * CellSize - Half, HeightAt(X, Y));
			UVs[I] = FVector2D(X, Y) * 0.05f;
		}
	}

	// Face-accumulated vertex normals (smoother than per-face flat)
	for (int32 Y = 0; Y < Cells; ++Y)
	{
		for (int32 X = 0; X < Cells; ++X)
		{
			const int32 I00 = Y * VertsPerSide + X;
			const int32 I10 = I00 + 1;
			const int32 I01 = I00 + VertsPerSide;
			const int32 I11 = I01 + 1;

			Triangles.Append({I00, I10, I11});
			Triangles.Append({I00, I11, I01});

			const FVector N1 = FVector::CrossProduct(Vertices[I10] - Vertices[I00], Vertices[I11] - Vertices[I00]).GetSafeNormal();
			const FVector N2 = FVector::CrossProduct(Vertices[I11] - Vertices[I00], Vertices[I01] - Vertices[I00]).GetSafeNormal();
			Normals[I00] += N1 + N2; Normals[I10] += N1; Normals[I11] += N1 + N2; Normals[I01] += N2;
		}
	}
	for (FVector& N : Normals) N = N.IsNearlyZero() ? FVector::UpVector : N.GetSafeNormal();

	ProcMesh->CreateMeshSection(0, Vertices, Triangles, Normals, UVs, {}, {}, true);

	if (BaseMaterial)
	{
		UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		Mat->SetVectorParameterValue("Color", FLinearColor(0.28f, 0.45f, 0.2f));
		ProcMesh->SetMaterial(0, Mat);
	}
}
