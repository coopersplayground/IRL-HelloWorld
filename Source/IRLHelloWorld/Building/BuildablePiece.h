#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Items/ItemTypes.h"
#include "BuildablePiece.generated.h"

class UPointLightComponent;
class UMaterialInterface;

// A placed structure: foundation, wall, door, campfire.
// Grid-snapped, server-spawned, ownership-tracked (clans later).
UCLASS()
class IRLHELLOWORLD_API ABuildablePiece : public AActor
{
	GENERATED_BODY()

public:
	ABuildablePiece();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static constexpr float GridCell = 200.f;

	static FVector SnapToGrid(const FVector& Location)
	{
		return FVector(
			FMath::GridSnap(Location.X, GridCell),
			FMath::GridSnap(Location.Y, GridCell),
			FMath::GridSnap(Location.Z, GridCell));
	}

	// Which piece this actor renders as — replicated.
	UPROPERTY(ReplicatedUsing=OnRep_Piece, BlueprintReadOnly, Category="Build")
	EItemId PieceItemId = EItemId::Foundation;

	void SetPieceItemId(EItemId Id);

	// Which clan/player owns this (index or ID later; PlayerState ptr for now)
	UPROPERTY(Replicated, BlueprintReadOnly, Category="Build")
	TObjectPtr<APlayerState> OwningPlayer;

	void SetOwningPlayer(APlayerState* PS) { OwningPlayer = PS; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UPointLightComponent> FireLight;

	UFUNCTION()
	void OnRep_Piece();

	void ApplyLook();

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BaseMaterial;
};
