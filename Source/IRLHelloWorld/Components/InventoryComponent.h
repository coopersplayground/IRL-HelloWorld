#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Items/ItemTypes.h"
#include "InventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);

UCLASS(ClassGroup=(Survival), meta=(BlueprintSpawnableComponent))
class IRLHELLOWORLD_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInventoryComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintPure, Category="Inventory")
	const TArray<FItemStack>& GetItems() const { return Items; }

	UFUNCTION(BlueprintPure, Category="Inventory")
	int32 CountItem(EItemId ItemId) const;

	UFUNCTION(BlueprintPure, Category="Inventory")
	bool HasItems(const TArray<FItemStack>& Required) const;

	// Server-authoritative. Called from server RPCs or server-side code.
	bool AddItem(EItemId ItemId, int32 Count);
	bool RemoveItems(const TArray<FItemStack>& ToRemove);

	UPROPERTY(BlueprintAssignable)
	FOnInventoryChanged OnInventoryChanged;

protected:
	UPROPERTY(ReplicatedUsing=OnRep_Items)
	TArray<FItemStack> Items;

	UFUNCTION()
	void OnRep_Items();
};
