#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Items/ItemTypes.h"
#include "World/Interactable.h"
#include "ResourceNode.generated.h"

class UMaterialInterface;

UENUM(BlueprintType)
enum class ENodeVisual : uint8
{
	Tree,
	Rock,
	Bush
};

UCLASS()
class IRLHELLOWORLD_API AResourceNode : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AResourceNode();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractPrompt_Implementation() const override;

	UFUNCTION(BlueprintCallable, Category="Harvest")
	void Harvest(AActor* Harvester, int32 ToolTier = 0);

	// Visual type is replicated; clients reconstruct the look via OnRep.
	UPROPERTY(ReplicatedUsing=OnRep_Visual)
	ENodeVisual Visual = ENodeVisual::Tree;

	void SetVisual(ENodeVisual Type);

	UPROPERTY(EditAnywhere, Category="Harvest")
	FItemStack YieldPerHit;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UStaticMeshComponent> Mesh;   // trunk / rock / bush body

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UStaticMeshComponent> Canopy; // foliage / secondary lumps

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UStaticMeshComponent> Canopy2;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UStaticMeshComponent> Canopy3;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SphereMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CylinderMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> ConeMesh;

	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category="Harvest")
	float MaxHits = 5.f;

	UPROPERTY(EditDefaultsOnly, Category="Harvest")
	float RespawnSeconds = 120.f;

	UPROPERTY(ReplicatedUsing=OnRep_HitsRemaining, VisibleInstanceOnly)
	float HitsRemaining;

	UFUNCTION()
	void OnRep_HitsRemaining();

	UFUNCTION()
	void OnRep_Visual();

	void ApplyVisual();
	void TintPart(UStaticMeshComponent* Part, const FLinearColor& Color);
	void SetPart(UStaticMeshComponent* Part, UStaticMesh* Shape, const FVector& Loc, const FVector& Scale, const FLinearColor& Color, const FRotator& Rot = FRotator::ZeroRotator);

	// Cached in ctor (FObjectFinder only legal there) for runtime tinting
	UPROPERTY()
	TObjectPtr<UMaterialInterface> BaseMaterial;

	void Deplete();
	void Respawn();
};
