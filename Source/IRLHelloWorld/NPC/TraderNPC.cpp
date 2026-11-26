#include "NPC/TraderNPC.h"
#include "Components/InventoryComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"

ATraderNPC::ATraderNPC()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Mesh->SetStaticMesh(Cube.Object);
	}
	Mesh->SetWorldScale3D(FVector(0.6f, 0.6f, 1.7f));
}

void ATraderNPC::Interact_Implementation(AActor* Interactor)
{
	// Client opens the trade UI (bound via Blueprint/UI event).
	// All offers are visible data; execution goes through TryExecuteTrade.
}

FText ATraderNPC::GetInteractPrompt_Implementation() const
{
	return NSLOCTEXT("Interact", "Trade", "Trade");
}

bool ATraderNPC::TryExecuteTrade(AActor* Interactor, int32 OfferIndex)
{
	if (!HasAuthority() || !Offers.IsValidIndex(OfferIndex) || !Interactor) return false;

	UInventoryComponent* Inv = Interactor->FindComponentByClass<UInventoryComponent>();
	if (!Inv) return false;

	const FTradeOffer& Offer = Offers[OfferIndex];
	if (!Inv->RemoveItems(Offer.Give)) return false;

	for (const FItemStack& Item : Offer.Receive)
	{
		Inv->AddItem(Item.ItemId, Item.Count);
	}
	return true;
}
