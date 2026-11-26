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

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UProceduralMeshComponent> ProcMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BaseMaterial;

	// Grid: Cells x Cells quads, each CellSize uu on a side.
	UPROPERTY(EditDefaultsOnly)
	int32 Cells = 160;

	UPROPERTY(EditDefaultsOnly)
	float CellSize = 120.f;   // 160*120 = 19,200uu = 192m island

	UPROPERTY(EditDefaultsOnly)
	float MaxHeight = 1400.f; // 14m rolling hills

	UPROPERTY(EditDefaultsOnly)
	float NoiseScale = 0.0009f;

private:
	float HeightAt(int32 X, int32 Y) const;
};
