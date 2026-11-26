#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TerrainActor.generated.h"

class UProceduralMeshComponent;

// Procedurally generated heightfield terrain — same seed on server and
// every client, so no mesh replication needed (each side computes the
// identical island). Physics + navmesh work via runtime collision.
UCLASS()
class IRLHELLOWORLD_API ATerrainActor : public AActor
{
	GENERATED_BODY()

public:
	ATerrainActor();

	virtual void BeginPlay() override;

	void Generate();

	// Analytic ground height at a world XY — the same function the mesh is built from.
	float HeightAtWorld(float WX, float WY) const;

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UProceduralMeshComponent> ProcMesh;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Water;

	// Ground cover: instanced grass, generated from the same seed on every machine
	UPROPERTY(VisibleAnywhere)
	TArray<TObjectPtr<class UHierarchicalInstancedStaticMeshComponent>> GrassLayers;

	UPROPERTY(EditDefaultsOnly)
	int32 GrassAttempts = 200000;

	void ScatterGrass();

	// World-wide grade: the template map's auto exposure washes everything out
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<class UPostProcessComponent> PostFX;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BaseMaterial;

	UPROPERTY(EditDefaultsOnly)
	float SeaLevel = 35.f;

	// Grid: Cells x Cells quads, each CellSize uu on a side.
	UPROPERTY(EditDefaultsOnly)
	int32 Cells = 160;

	UPROPERTY(EditDefaultsOnly)
	float CellSize = 120.f;   // 160*120 = 19,200uu = 192m island

	UPROPERTY(EditDefaultsOnly)
	float MaxHeight = 900.f;  // 9m rolling hills

	UPROPERTY(EditDefaultsOnly)
	float NoiseScale = 0.00035f; // per world unit: ~28m hill wavelength
};
