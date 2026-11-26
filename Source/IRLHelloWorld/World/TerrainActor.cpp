#include "World/TerrainActor.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInterface.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/PostProcessComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"

ATerrainActor::ATerrainActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true; // actor replicates; mesh is generated locally per side

	ProcMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ProcMesh"));
	RootComponent = ProcMesh;
	ProcMesh->bUseAsyncCooking = false; // collision must exist before nodes sample ground

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMat(TEXT("/Game/Materials/M_Terrain.M_Terrain"));
	if (BaseMat.Succeeded())
	{
		BaseMaterial = BaseMat.Object;
	}

	// Ground cover layers; meshes are assigned in Generate() (see LoadOptionalAssets note in ResourceNode)
	for (int32 L = 0; L < 4; ++L)
	{
		UHierarchicalInstancedStaticMeshComponent* Layer = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(*FString::Printf(TEXT("Grass%d"), L));
		Layer->SetupAttachment(ProcMesh);
		Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Layer->SetCastShadow(false);
		Layer->SetCullDistances(2200, 3600);
		GrassLayers.Add(Layer);
	}

	PostFX = CreateDefaultSubobject<UPostProcessComponent>(TEXT("PostFX"));
	PostFX->SetupAttachment(ProcMesh);
	PostFX->bUnbound = true;
	PostFX->Settings.bOverride_AutoExposureBias = true;
	PostFX->Settings.AutoExposureBias = -1.1f;

	// Sea: one big glossy sheet that also hides the template map's grid floor
	Water = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Water"));
	Water->SetupAttachment(ProcMesh);
	Water->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Water->SetCastShadow(false);
	Water->SetRelativeLocation(FVector(0.f, 0.f, SeaLevel));
	Water->SetRelativeScale3D(FVector(4000.f, 4000.f, 1.f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> WaterMat(TEXT("/Game/Materials/M_Water.M_Water"));
	if (Plane.Succeeded()) Water->SetStaticMesh(Plane.Object);
	if (WaterMat.Succeeded()) Water->SetMaterial(0, WaterMat.Object);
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
	Normals.SetNumZeroed(VertsPerSide * VertsPerSide); // accumulated with += below, so must start at zero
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
			UVs[I] = FVector2D(WX, WY) / 400.f; // 4m texture repeat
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

	// Ground cover by height and slope: sand at the shore, rock on steep faces, grass elsewhere
	TArray<FLinearColor> Colors;
	Colors.SetNumUninitialized(Vertices.Num());
	const FLinearColor Grass(0.10f, 0.19f, 0.05f), DryGrass(0.21f, 0.22f, 0.08f), Rock(0.13f, 0.125f, 0.115f), Sand(0.5f, 0.42f, 0.27f);
	for (int32 I = 0; I < Vertices.Num(); ++I)
	{
		const FVector& V = Vertices[I];
		const float Patch = FMath::PerlinNoise2D(FVector2D(V.X, V.Y) * 0.0011f + FVector2D(11.1f, 5.7f)) * 0.5f + 0.5f;
		FLinearColor C = FMath::Lerp(Grass, DryGrass, FMath::SmoothStep(0.35f, 0.75f, Patch));
		C = FMath::Lerp(Rock, C, FMath::SmoothStep(0.68f, 0.80f, (float)Normals[I].Z));
		C = FMath::Lerp(Sand, C, FMath::SmoothStep(SeaLevel + 15.f, SeaLevel + 90.f, (float)V.Z));
		Colors[I] = C;
	}

	ProcMesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, Colors, {}, true, false);

	if (BaseMaterial)
	{
		ProcMesh->SetMaterial(0, BaseMaterial);
	}

	ScatterGrass();
}

void ATerrainActor::ScatterGrass()
{
	// Optional grass library (third-party); skipped silently when not installed
	const TCHAR* Paths[] = {
		TEXT("/Game/PN_GrassLibrary/Meshes/grassMesh/grass_01_01_mesh.grass_01_01_mesh"),
		TEXT("/Game/PN_GrassLibrary/Meshes/grassMesh/grass_06_02_mesh.grass_06_02_mesh"),
		TEXT("/Game/PN_GrassLibrary/Meshes/grassMesh/grass_09_04_mesh.grass_09_04_mesh"),
		TEXT("/Game/PN_GrassLibrary/Meshes/grassMesh/grass_03_05_mesh.grass_03_05_mesh") };
	for (int32 L = 0; L < GrassLayers.Num(); ++L)
	{
		UStaticMesh* GrassMesh = LoadObject<UStaticMesh>(nullptr, Paths[L], nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!GrassMesh) return;
		GrassLayers[L]->SetStaticMesh(GrassMesh);
	}

	TArray<TArray<FTransform>> PerLayer;
	PerLayer.SetNum(GrassLayers.Num());
	// Mostly short turf, a little of the taller clumps
	const float Weights[] = { 0.55f, 0.85f, 0.95f, 1.0f };

	FRandomStream Rng(1337);
	const float Radius = Cells * CellSize * 0.5f;
	for (int32 I = 0; I < GrassAttempts; ++I)
	{
		const float X = Rng.FRandRange(-Radius, Radius);
		const float Y = Rng.FRandRange(-Radius, Radius);
		const float Pick = Rng.FRand();
		const float Yaw = Rng.FRandRange(0.f, 360.f);
		const float Scale = Rng.FRandRange(1.0f, 1.8f);

		const float Z = HeightAtWorld(X, Y);
		if (Z < SeaLevel + 100.f) continue; // sand and sea stay bare
		const float D = 40.f;
		const FVector N = FVector(Z - HeightAtWorld(X + D, Y), Z - HeightAtWorld(X, Y + D), D).GetSafeNormal();
		if (N.Z < 0.78f) continue;         // bare rock on steep faces

		int32 Layer = 0;
		while (Layer < GrassLayers.Num() - 1 && Pick > Weights[FMath::Min(Layer, 3)]) ++Layer;
		const FQuat Rot = FQuat::FindBetweenNormals(FVector::UpVector, N) * FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaw));
		PerLayer[Layer].Emplace(Rot, FVector(X, Y, Z - 3.f), FVector(Scale));
	}

	for (int32 L = 0; L < GrassLayers.Num(); ++L)
	{
		GrassLayers[L]->ClearInstances();
		GrassLayers[L]->AddInstances(PerLayer[L], false);
	}
}
