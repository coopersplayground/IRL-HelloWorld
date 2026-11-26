#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Items/ItemTypes.h"
#include "World/Interactable.h"
#include "TraderNPC.generated.h"

USTRUCT(BlueprintType)
struct FTradeOffer
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FItemStack> Give;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FItemStack> Receive;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Label;
};

// Deterministic trade only — an LLM can drive dialogue later, but
// prices/offers are data and executed server-side. Never let a model
// decide what a trade costs.
UCLASS()
class IRLHELLOWORLD_API ATraderNPC : public APawn, public IInteractable
{
	GENERATED_BODY()

public:
	ATraderNPC();

	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractPrompt_Implementation() const override;

	// Executes a trade if interactor can pay. Server-only effects.
	UFUNCTION(BlueprintCallable, Category="Trade")
	bool TryExecuteTrade(AActor* Interactor, int32 OfferIndex);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<class UCapsuleComponent> Capsule;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<USkeletalMeshComponent> Mesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Trade")
	TArray<FTradeOffer> Offers;
};
