#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Items/ItemTypes.h"
#include "BuildablePiece.generated.h"

// A placed structure: foundation, wall, door, campfire.
// Grid-snapped, server-spawned, ownership-tracked (clans later).
UCLASS()
class IRLHELLOWORLD_API ABuildablePiece : public AActor
{
	GENERATED_BODY()

public:
	ABuildablePiece();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// World-space grid cell size. 2m matches typical snap-building games.
	static constexpr float GridCell = 200.f;

	static FVector SnapToGrid(const FVector& Location)
	{
		return FVector(
			FMath::GridSnap(Location.X, GridCell),
			FMath::GridSnap(Location.Y, GridCell),
			FMath::GridSnap(Location.Z, GridCell));
	}

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Build")
	EItemId PieceItemId = EItemId::Foundation;

	// Which clan/player owns this (index or ID later; PlayerState ptr for now)
	UPROPERTY(Replicated, BlueprintReadOnly, Category="Build")
	TObjectPtr<APlayerState> OwningPlayer;

public:
	void SetOwningPlayer(APlayerState* PS) { OwningPlayer = PS; }
};
