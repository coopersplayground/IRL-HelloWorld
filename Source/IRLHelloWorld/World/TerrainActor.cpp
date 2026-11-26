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

float ATerrainActor::HeightAtWorld(float WX, float WY) const
{
	const float Half = Cells * CellSize * 0.5f;
	const float U = WX / Half;   // -1..1
	const float V = WY / Half;

	// Octaved Perlin sampled in world space → rolling hills
	const FVector2D P(WX * NoiseScale + 37.3f, WY * NoiseScale + 91.7f);
	float H =
		FMath::PerlinNoise2D(P) * 1.0f +
		FMath::PerlinNoise2D(P * 3.f) * 0.4f +
		FMath::PerlinNoise2D(P * 9.f) * 0.15f;
	H = FMath::Clamp((H + 1.f) * 0.5f, 0.f, 1.f);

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
			const float WX = X * CellSize - Half;
			const float WY = Y * CellSize - Half;
			Vertices[I] = FVector(WX, WY, HeightAtWorld(WX, WY));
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

			Triangles.Append({I00, I11, I10});
			Triangles.Append({I00, I01, I11});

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
