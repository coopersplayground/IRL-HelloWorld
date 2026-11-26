#include "World/ResourceNode.h"
#include "Components/InventoryComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

AResourceNode::AResourceNode()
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

	HitsRemaining = MaxHits;
}

void AResourceNode::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AResourceNode, HitsRemaining);
	DOREPLIFETIME(AResourceNode, TintColor);
}

void AResourceNode::Interact_Implementation(AActor* Interactor)
{
	Harvest(Interactor);
}

FText AResourceNode::GetInteractPrompt_Implementation() const
{
	return NSLOCTEXT("Interact", "Harvest", "Harvest");
}

void AResourceNode::Harvest(AActor* Harvester, int32 ToolTier)
{
	if (!HasAuthority() || HitsRemaining <= 0.f) return;

	HitsRemaining -= 1.f;

	if (UInventoryComponent* Inv = Harvester ? Harvester->FindComponentByClass<UInventoryComponent>() : nullptr)
	{
		Inv->AddItem(YieldPerHit.ItemId, YieldPerHit.Count);
	}

	if (HitsRemaining <= 0.f)
	{
		Deplete();
	}
}

void AResourceNode::Deplete()
{
	SetActorHiddenInGame(true);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (RespawnSeconds > 0.f)
	{
		FTimerHandle Timer;
		GetWorldTimerManager().SetTimer(Timer, this, &AResourceNode::Respawn, RespawnSeconds, false);
	}
	else
	{
		Destroy();
	}
}

void AResourceNode::Respawn()
{
	HitsRemaining = MaxHits;
	SetActorHiddenInGame(false);
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
}

void AResourceNode::Tint(const FLinearColor& Color)
{
	TintColor = Color;
	OnRep_TintColor();
}

void AResourceNode::OnRep_TintColor()
{
	if (Mesh && Mesh->GetMaterial(0))
	{
		UMaterialInstanceDynamic* Mat = Mesh->CreateAndSetMaterialInstanceDynamic(0);
		Mat->SetVectorParameterValue("Color", TintColor);
	}
}

void AResourceNode::OnRep_HitsRemaining()
{
}
