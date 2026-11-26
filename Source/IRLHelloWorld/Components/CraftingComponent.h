#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Items/ItemTypes.h"
#include "CraftingComponent.generated.h"

class UInventoryComponent;

UCLASS(ClassGroup=(Survival), meta=(BlueprintSpawnableComponent))
class IRLHELLOWORLD_API UCraftingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Data-driven recipes — loaded from defaults/DT later.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Crafting")
	TArray<FRecipeDef> Recipes;

	// Craft on server: consume ingredients, grant output.
	UFUNCTION(BlueprintCallable, Category="Crafting")
	bool TryCraft(UInventoryComponent* Inventory, int32 RecipeIndex);

	UFUNCTION(BlueprintPure, Category="Crafting")
	bool CanCraft(UInventoryComponent* Inventory, int32 RecipeIndex) const;
};
