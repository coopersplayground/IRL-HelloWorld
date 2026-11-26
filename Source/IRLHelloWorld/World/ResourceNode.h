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

	// Scanned vegetation (skeletal: Megaplant assets ship with wind skeletons)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<USkeletalMeshComponent> Plant;

	// Optional third-party assets; shape-built fallbacks are used when absent
	UPROPERTY()
	TArray<TObjectPtr<USkeletalMesh>> TreeMeshes;

	UPROPERTY()
	TArray<TObjectPtr<USkeletalMesh>> FernMeshes;

	// Scanned boulders (Megascans) — native materials, real collision
	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> RockMeshes;

	// Windswept coast tree from the Yongmeori pack (static mesh)
	UPROPERTY()
	TObjectPtr<UStaticMesh> CoastTreeMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> RockMaterial;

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
	void TintPart(UStaticMeshComponent* Part, const FLinearColor& Color, UMaterialInterface* Material = nullptr);
	void SetNativePart(UStaticMeshComponent* Part, UStaticMesh* Shape, const FVector& Loc, const FVector& Scale, const FRotator& Rot);
	void LoadOptionalAssets();
	bool bOptionalAssetsLoaded = false;
	void SetCollider(UStaticMesh* Shape, const FVector& Loc, const FVector& Scale);
	void SetPart(UStaticMeshComponent* Part, UStaticMesh* Shape, const FVector& Loc, const FVector& Scale, const FLinearColor& Color, const FRotator& Rot = FRotator::ZeroRotator, UMaterialInterface* Material = nullptr);

	// Cached in ctor (FObjectFinder only legal there) for runtime tinting
	UPROPERTY()
	TObjectPtr<UMaterialInterface> BaseMaterial;

	void Deplete();
	void Respawn();
};
