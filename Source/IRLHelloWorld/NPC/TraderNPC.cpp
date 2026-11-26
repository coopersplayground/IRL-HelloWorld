#include "NPC/TraderNPC.h"
#include "Components/InventoryComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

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
	Mesh->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.7f));

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMat.Succeeded())
	{
		UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(BaseMat.Object, this);
		Mat->SetVectorParameterValue("Color", FLinearColor(0.95f, 0.8f, 0.1f));
		Mesh->SetMaterial(0, Mat);
	}

	// The PoC's entire economy: 10 wood buys a stone axe.
	FItemStack Give; Give.ItemId = EItemId::Wood; Give.Count = 10;
	FItemStack Get; Get.ItemId = EItemId::StoneAxe; Get.Count = 1;
	FTradeOffer Offer;
	Offer.Give = {Give};
	Offer.Receive = {Get};
	Offer.Label = NSLOCTEXT("Trade", "Axe", "10 Wood -> Stone Axe");
	Offers = {Offer};
}

void ATraderNPC::Interact_Implementation(AActor* Interactor)
{
	// PoC trade: E executes offer 0 (the axe). Real UI comes with M1.
	if (TryExecuteTrade(Interactor, 0))
	{
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Yellow, TEXT("TRADED: 10 Wood -> Stone Axe"));
	}
	else
	{
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Orange, TEXT("Need 10 wood to trade"));
	}
}

FText ATraderNPC::GetInteractPrompt_Implementation() const
{
	return Offers.IsEmpty()
		? NSLOCTEXT("Interact", "Trade", "Trade")
		: Offers[0].Label;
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
