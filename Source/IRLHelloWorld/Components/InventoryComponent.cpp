#include "Components/InventoryComponent.h"
#include "Net/UnrealNetwork.h"

UInventoryComponent::UInventoryComponent()
{
	SetIsReplicatedByDefault(true);
}

void UInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UInventoryComponent, Items);
}

int32 UInventoryComponent::CountItem(EItemId ItemId) const
{
	int32 Total = 0;
	for (const FItemStack& Stack : Items)
	{
		if (Stack.ItemId == ItemId) Total += Stack.Count;
	}
	return Total;
}

bool UInventoryComponent::HasItems(const TArray<FItemStack>& Required) const
{
	for (const FItemStack& Req : Required)
	{
		if (CountItem(Req.ItemId) < Req.Count) return false;
	}
	return true;
}

bool UInventoryComponent::AddItem(EItemId ItemId, int32 Count)
{
	if (ItemId == EItemId::None || Count <= 0) return false;

	for (FItemStack& Stack : Items)
	{
		if (Stack.ItemId == ItemId)
		{
			Stack.Count += Count;
			OnInventoryChanged.Broadcast();
			return true;
		}
	}

	FItemStack NewStack;
	NewStack.ItemId = ItemId;
	NewStack.Count = Count;
	Items.Add(NewStack);
	OnInventoryChanged.Broadcast();
	return true;
}

bool UInventoryComponent::RemoveItems(const TArray<FItemStack>& ToRemove)
{
	if (!HasItems(ToRemove)) return false;

	for (const FItemStack& Req : ToRemove)
	{
		int32 Remaining = Req.Count;
		for (int32 i = Items.Num() - 1; i >= 0 && Remaining > 0; --i)
		{
			if (Items[i].ItemId == Req.ItemId)
			{
				const int32 Take = FMath::Min(Items[i].Count, Remaining);
				Items[i].Count -= Take;
				Remaining -= Take;
				if (Items[i].Count <= 0) Items.RemoveAt(i);
			}
		}
	}
	OnInventoryChanged.Broadcast();
	return true;
}

void UInventoryComponent::OnRep_Items()
{
	OnInventoryChanged.Broadcast();
}
