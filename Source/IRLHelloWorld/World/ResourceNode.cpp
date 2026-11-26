#include "World/ResourceNode.h"
#include "Components/InventoryComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

AResourceNode::AResourceNode()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);

	Canopy = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Canopy"));
	Canopy->SetupAttachment(SceneRoot);
	// Leaves don't block shots or movement — walk under trees
	Canopy->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Mesh->SetStaticMesh(Cube.Object);
		Canopy->SetStaticMesh(Cube.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMat.Succeeded())
	{
		BaseMaterial = BaseMat.Object;
	}

	HitsRemaining = MaxHits;
	ApplyVisual();
}

void AResourceNode::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AResourceNode, HitsRemaining);
	DOREPLIFETIME(AResourceNode, Visual);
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

void AResourceNode::OnRep_HitsRemaining()
{
}

void AResourceNode::SetVisual(ENodeVisual Type)
{
	Visual = Type;
	ApplyVisual();
}

void AResourceNode::OnRep_Visual()
{
	ApplyVisual();
}

void AResourceNode::TintPart(UStaticMeshComponent* Part, const FLinearColor& Color)
{
	if (Part && BaseMaterial)
	{
		UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(BaseMaterial, Part);
		Mat->SetVectorParameterValue("Color", Color);
		Part->SetMaterial(0, Mat);
	}
}

void AResourceNode::ApplyVisual()
{
	// Engine cube is 100uu centered; scales/offsets below are in that space.
	switch (Visual)
	{
	case ENodeVisual::Tree:
		// Brown trunk + green cube canopy on top
		Mesh->SetHiddenInGame(false);
		Canopy->SetHiddenInGame(false);
		Mesh->SetRelativeScale3D(FVector(0.45f, 0.45f, 4.f));
		Mesh->SetRelativeLocation(FVector(0.f, 0.f, 200.f));
		Canopy->SetRelativeScale3D(FVector(2.4f, 2.4f, 1.6f));
		Canopy->SetRelativeLocation(FVector(0.f, 0.f, 330.f));
		TintPart(Mesh, FLinearColor(0.35f, 0.2f, 0.08f));
		TintPart(Canopy, FLinearColor(0.1f, 0.45f, 0.1f));
		break;

	case ENodeVisual::Rock:
		Mesh->SetHiddenInGame(false);
		Canopy->SetHiddenInGame(true);
		Mesh->SetRelativeScale3D(FVector(2.2f, 1.8f, 1.2f));
		Mesh->SetRelativeLocation(FVector(0.f, 0.f, 55.f));
		TintPart(Mesh, FLinearColor(0.4f, 0.4f, 0.45f));
		break;

	case ENodeVisual::Bush:
		Mesh->SetHiddenInGame(false);
		Canopy->SetHiddenInGame(true);
		Mesh->SetRelativeScale3D(FVector(1.1f, 1.1f, 0.7f));
		Mesh->SetRelativeLocation(FVector(0.f, 0.f, 35.f));
		TintPart(Mesh, FLinearColor(0.25f, 0.5f, 0.15f));
		break;
	}
}
