#include "Components/CraftingComponent.h"
#include "Components/InventoryComponent.h"

bool UCraftingComponent::CanCraft(UInventoryComponent* Inventory, int32 RecipeIndex) const
{
	if (!Inventory || !Recipes.IsValidIndex(RecipeIndex)) return false;
	return Inventory->HasItems(Recipes[RecipeIndex].Ingredients);
}

bool UCraftingComponent::TryCraft(UInventoryComponent* Inventory, int32 RecipeIndex)
{
	// Only the server mutates inventory state.
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority() || !CanCraft(Inventory, RecipeIndex)) return false;

	const FRecipeDef& Recipe = Recipes[RecipeIndex];
	if (!Inventory->RemoveItems(Recipe.Ingredients)) return false;

	Inventory->AddItem(Recipe.OutputItem, Recipe.OutputCount);
	return true;
}
