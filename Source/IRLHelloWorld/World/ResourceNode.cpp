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

	auto MakeFoliage = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(SceneRoot);
		// Foliage doesn't block shots or movement — walk under trees
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return C;
	};
	Canopy = MakeFoliage(TEXT("Canopy"));
	Canopy2 = MakeFoliage(TEXT("Canopy2"));
	Canopy3 = MakeFoliage(TEXT("Canopy3"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
	SphereMesh = Sphere.Object;
	CylinderMesh = Cylinder.Object;
	ConeMesh = Cone.Object;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMat(TEXT("/Game/Materials/M_Prop.M_Prop"));
	if (BaseMat.Succeeded())
	{
		BaseMaterial = BaseMat.Object;
	}

	HitsRemaining = MaxHits;
	ApplyVisual();
}

void AResourceNode::BeginPlay()
{
	Super::BeginPlay();
	// Shape variation is seeded from world position, which is only known once spawned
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

void AResourceNode::SetPart(UStaticMeshComponent* Part, UStaticMesh* Shape, const FVector& Loc, const FVector& Scale, const FLinearColor& Color, const FRotator& Rot)
{
	Part->SetHiddenInGame(false);
	Part->SetStaticMesh(Shape);
	Part->SetRelativeLocationAndRotation(Loc, Rot);
	Part->SetRelativeScale3D(Scale);
	TintPart(Part, Color);
}

void AResourceNode::ApplyVisual()
{
	// Deterministic per-position variation: server and clients build the same shape
	// without replicating anything beyond the visual type.
	const FVector P = GetActorLocation();
	FRandomStream Rng(HashCombine(GetTypeHash(FMath::RoundToInt32(P.X / 50.f)), GetTypeHash(FMath::RoundToInt32(P.Y / 50.f))));
	const float S = Rng.FRandRange(0.85f, 1.5f);
	const float Yaw = Rng.FRandRange(0.f, 360.f);
	auto Off = [&](float X, float Y, float Z) { return FVector(X, Y, 0.f).RotateAngleAxis(Yaw, FVector::UpVector) * S + FVector(0.f, 0.f, Z * S); };
	auto Shade = [&](const FLinearColor& C) { const float K = Rng.FRandRange(0.8f, 1.2f); return FLinearColor(C.R * K, C.G * K, C.B * K); };

	Canopy->SetHiddenInGame(true);
	Canopy2->SetHiddenInGame(true);
	Canopy3->SetHiddenInGame(true);

	// Basic shapes are 100uu across, centered on their pivot.
	switch (Visual)
	{
	case ENodeVisual::Tree:
	{
		const FLinearColor Bark(0.11f, 0.065f, 0.035f);
		if (Rng.FRand() < 0.45f)
		{
			// Conifer: tapered tiers
			const FLinearColor Needle = Shade(FLinearColor(0.025f, 0.09f, 0.035f));
			SetPart(Mesh, CylinderMesh, Off(0, 0, 110), FVector(0.3f, 0.3f, 2.2f) * S, Bark);
			SetPart(Canopy, ConeMesh, Off(0, 0, 290), FVector(3.1f, 3.1f, 2.6f) * S, Needle);
			SetPart(Canopy2, ConeMesh, Off(0, 0, 440), FVector(2.4f, 2.4f, 2.4f) * S, Needle);
			SetPart(Canopy3, ConeMesh, Off(0, 0, 590), FVector(1.6f, 1.6f, 2.2f) * S, Needle);
		}
		else
		{
			// Broadleaf: trunk + clustered crown
			const FLinearColor Leaf = Shade(FLinearColor(0.05f, 0.15f, 0.03f));
			SetPart(Mesh, CylinderMesh, Off(0, 0, 160), FVector(0.38f, 0.38f, 3.2f) * S, Bark);
			SetPart(Canopy, SphereMesh, Off(0, 0, 400), FVector(3.3f, 3.3f, 2.7f) * S, Leaf);
			SetPart(Canopy2, SphereMesh, Off(110, 50, 340), FVector(2.3f, 2.3f, 1.9f) * S, Leaf * 0.9f);
			SetPart(Canopy3, SphereMesh, Off(-90, -70, 360), FVector(2.1f, 2.1f, 1.8f) * S, Leaf * 1.1f);
		}
		break;
	}

	case ENodeVisual::Rock:
	{
		const FLinearColor Stone = Shade(FLinearColor(0.2f, 0.19f, 0.18f));
		const FRotator Tilt(Rng.FRandRange(-12.f, 12.f), Yaw, Rng.FRandRange(-12.f, 12.f));
		SetPart(Mesh, SphereMesh, Off(0, 0, 35), FVector(2.4f, 1.8f, 1.3f) * S, Stone, Tilt);
		SetPart(Canopy, SphereMesh, Off(95, 30, 20), FVector(1.4f, 1.6f, 0.9f) * S, Stone * 0.85f, Tilt);
		break;
	}

	case ENodeVisual::Bush:
	{
		const FLinearColor Leaf = Shade(FLinearColor(0.07f, 0.19f, 0.04f));
		SetPart(Mesh, SphereMesh, Off(0, 0, 38), FVector(1.3f, 1.3f, 1.0f) * S, Leaf);
		SetPart(Canopy, SphereMesh, Off(45, 20, 30), FVector(0.9f, 0.9f, 0.75f) * S, Leaf * 0.9f);
		SetPart(Canopy2, SphereMesh, Off(-40, -25, 28), FVector(0.8f, 0.8f, 0.7f) * S, Leaf * 1.1f);
		break;
	}
	}
}
