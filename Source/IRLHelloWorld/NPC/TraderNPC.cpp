#include "NPC/TraderNPC.h"
#include "Components/InventoryComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimationAsset.h"

ATraderNPC::ATraderNPC()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	Capsule->InitCapsuleSize(38.f, 88.f);
	Capsule->SetCollisionProfileName(TEXT("Pawn"));
	Capsule->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); // interact trace
	RootComponent = Capsule;

	// Human trader: mannequin (Quinn) standing in an idle loop
	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Capsule);
	Mesh->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -88.f), FRotator(0.f, -90.f, 0.f));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> BodyMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
	static ConstructorHelpers::FObjectFinder<UAnimationAsset> Idle(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
	if (BodyMesh.Succeeded()) Mesh->SetSkeletalMesh(BodyMesh.Object);
	if (Idle.Succeeded())
	{
		Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		Mesh->AnimationData.AnimToPlay = Idle.Object;
		Mesh->AnimationData.bSavedLooping = true;
		Mesh->AnimationData.bSavedPlaying = true;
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
