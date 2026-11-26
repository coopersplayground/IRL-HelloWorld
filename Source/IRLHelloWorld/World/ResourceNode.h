#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Items/ItemTypes.h"
#include "World/Interactable.h"
#include "ResourceNode.generated.h"

UCLASS()
class IRLHELLOWORLD_API AResourceNode : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	AResourceNode();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractPrompt_Implementation() const override;

	// Hit a node with a tool — distinct from interact so tools can
	// have different yields later.
	UFUNCTION(BlueprintCallable, Category="Harvest")
	void Harvest(AActor* Harvester, int32 ToolTier = 0);

	UPROPERTY(EditAnywhere, Category="Harvest")
	FItemStack YieldPerHit;

	// Replicated tint — material overrides don't replicate, so the
	// color itself does and clients re-apply it via OnRep.
	UPROPERTY(ReplicatedUsing=OnRep_TintColor)
	FLinearColor TintColor = FLinearColor::White;

	void Tint(const FLinearColor& Color);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditDefaultsOnly, Category="Harvest")
	float MaxHits = 5.f;

	UPROPERTY(EditDefaultsOnly, Category="Harvest")
	float RespawnSeconds = 120.f;

	UPROPERTY(ReplicatedUsing=OnRep_HitsRemaining, VisibleInstanceOnly)
	float HitsRemaining;

	UFUNCTION()
	void OnRep_HitsRemaining();

	UFUNCTION()
	void OnRep_TintColor();

	void Deplete();
	void Respawn();
};
