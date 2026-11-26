#include "World/ResourceNode.h"
#include "Components/InventoryComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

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

	Plant = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Plant"));
	Plant->SetupAttachment(SceneRoot);
	Plant->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMat(TEXT("/Game/Materials/M_Prop.M_Prop"));
	if (BaseMat.Succeeded())
	{
		BaseMaterial = BaseMat.Object;
	}

	HitsRemaining = MaxHits;
}

// Third-party assets are loaded at spawn time, never from the class default object:
// they depend on plugin modules that are not up yet when this module's CDOs are built.
void AResourceNode::LoadOptionalAssets()
{
	if (bOptionalAssetsLoaded) return;
	bOptionalAssetsLoaded = true;
	for (const TCHAR* Path : {
		TEXT("/Game/Megaplant_Library/Tree_Utah_Juniper/Tree_Utah_Juniper_01/Tree_Utah_Juniper_01_A.Tree_Utah_Juniper_01_A"),
		TEXT("/Game/Megaplant_Library/Tree_Utah_Juniper/Tree_Utah_Juniper_01/Tree_Utah_Juniper_01_B.Tree_Utah_Juniper_01_B"),
		TEXT("/Game/Megaplant_Library/Tree_Utah_Juniper/Tree_Utah_Juniper_01/Tree_Utah_Juniper_01_C.Tree_Utah_Juniper_01_C"),
		TEXT("/Game/Megaplant_Library/Tree_Utah_Juniper/Tree_Utah_Juniper_01/Tree_Utah_Juniper_01_D.Tree_Utah_Juniper_01_D") })
	{
		if (USkeletalMesh* M = LoadObject<USkeletalMesh>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet)) TreeMeshes.Add(M);
	}
	for (const TCHAR* Path : {
		TEXT("/Game/Megaplant_Library/Plant_Bracken_Fern/Plant_Bracken_Fern_01/Plant_Bracken_Fern_01_A.Plant_Bracken_Fern_01_A"),
		TEXT("/Game/Megaplant_Library/Plant_Bracken_Fern/Plant_Bracken_Fern_01/Plant_Bracken_Fern_01_B.Plant_Bracken_Fern_01_B"),
		TEXT("/Game/Megaplant_Library/Plant_Bulrush/Plant_Bulrush_01/Plant_Common_Bulrush_01_A.Plant_Common_Bulrush_01_A"),
		TEXT("/Game/Megaplant_Library/Plant_Bulrush/Plant_Bulrush_01/Plant_Common_Bulrush_01_B.Plant_Common_Bulrush_01_B") })
	{
		if (USkeletalMesh* M = LoadObject<USkeletalMesh>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet)) FernMeshes.Add(M);
	}
	// Scanned rocks — normalised to node size at spawn, so pack sizes don't matter
	for (const TCHAR* Path : {
		TEXT("/Game/Fab/Megascans/3D/Mossy_Rocks_tixjbfdfa/Medium/tixjbfdfa_tier_2/StaticMeshes/tixjbfdfa_tier_2.tixjbfdfa_tier_2"),
		TEXT("/Game/Fab/Megascans/3D/Mossy_Rocks_tjmudcfda/Medium/tjmudcfda_tier_2/StaticMeshes/tjmudcfda_tier_2.tjmudcfda_tier_2"),
		TEXT("/Game/Fab/Megascans/3D/Nordic_Beach_Rocks_ulznddxva/Medium/ulznddxva_tier_2/StaticMeshes/ulznddxva_tier_2.ulznddxva_tier_2"),
		TEXT("/Game/Fab/Megascans/3D/Nordic_Beach_Rocks_vcxmcjoqa/Medium/vcxmcjoqa_tier_2/StaticMeshes/vcxmcjoqa_tier_2.vcxmcjoqa_tier_2"),
		TEXT("/Game/Fab/Megascans/3D/Volcanic_Dolerite_Rocks_qhEee/Medium/qhEee_tier_2/StaticMeshes/qhEee_tier_2.qhEee_tier_2"),
		TEXT("/Game/Fab/Megascans/3D/Volcanic_Dolerite_Rocks_qhEgj/Medium/qhEgj_tier_2/StaticMeshes/qhEgj_tier_2.qhEgj_tier_2"),
		TEXT("/Game/Fab/Megascans/3D/Thai_Beach_Rocks_ueopcguga/Medium/ueopcguga_tier_2/StaticMeshes/ueopcguga_tier_2.ueopcguga_tier_2"),
		TEXT("/Game/Fab/Megascans/3D/Granite_Rocks_pfyss/Medium/pfyss_tier_2/StaticMeshes/pfyss_tier_2.pfyss_tier_2") })
	{
		if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet)) RockMeshes.Add(M);
	}
	CoastTreeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/YongmeoriCoast/Mesh/Foliage/SM_YMC_Tree_02.SM_YMC_Tree_02"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	RockMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_Rock.M_Rock"), nullptr, LOAD_NoWarn | LOAD_Quiet);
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

void AResourceNode::TintPart(UStaticMeshComponent* Part, const FLinearColor& Color, UMaterialInterface* Material)
{
	UMaterialInterface* Base = Material ? Material : BaseMaterial.Get();
	if (Part && Base)
	{
		UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, Part);
		Mat->SetVectorParameterValue("Color", Color);
		Part->SetMaterial(0, Mat);
	}
}

// Asset with its own authored materials (no tint override)
void AResourceNode::SetNativePart(UStaticMeshComponent* Part, UStaticMesh* Shape, const FVector& Loc, const FVector& Scale, const FRotator& Rot)
{
	Part->SetHiddenInGame(false);
	Part->EmptyOverrideMaterials();
	Part->SetStaticMesh(Shape);
	Part->SetRelativeLocationAndRotation(Loc, Rot);
	Part->SetRelativeScale3D(Scale);
}

// Invisible body that blocks movement and catches the interact trace
void AResourceNode::SetCollider(UStaticMesh* Shape, const FVector& Loc, const FVector& Scale)
{
	Mesh->SetStaticMesh(Shape);
	Mesh->SetRelativeLocationAndRotation(Loc, FRotator::ZeroRotator);
	Mesh->SetRelativeScale3D(Scale);
	Mesh->SetVisibility(false);
	Mesh->SetCastShadow(false);
}

void AResourceNode::SetPart(UStaticMeshComponent* Part, UStaticMesh* Shape, const FVector& Loc, const FVector& Scale, const FLinearColor& Color, const FRotator& Rot, UMaterialInterface* Material)
{
	Part->SetHiddenInGame(false);
	Part->SetStaticMesh(Shape);
	Part->SetRelativeLocationAndRotation(Loc, Rot);
	Part->SetRelativeScale3D(Scale);
	TintPart(Part, Color, Material);
}

void AResourceNode::ApplyVisual()
{
	LoadOptionalAssets();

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
	Plant->SetHiddenInGame(true);
	Mesh->SetVisibility(true);
	Mesh->SetCastShadow(true);

	// Basic shapes are 100uu across, centered on their pivot.
	switch (Visual)
	{
	case ENodeVisual::Tree:
	{
		if (CoastTreeMesh && Rng.FRand() < 0.25f)
		{
			// Windswept coast tree (static mesh) + invisible trunk collider
			const float TS = S * 1.7f;
			SetNativePart(Canopy, CoastTreeMesh, FVector::ZeroVector, FVector(TS), FRotator(0.f, Yaw, 0.f));
			SetCollider(CylinderMesh, FVector(0.f, 0.f, 110.f * TS), FVector(0.7f * TS, 0.7f * TS, 2.2f * TS));
			break;
		}
		if (TreeMeshes.Num() > 0)
		{
			// Scanned tree + invisible trunk collider
			const float TS = S * 1.35f;
			Plant->SetSkeletalMesh(TreeMeshes[Rng.RandRange(0, TreeMeshes.Num() - 1)]);
			Plant->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator(0.f, Yaw, 0.f));
			Plant->SetRelativeScale3D(FVector(TS));
			Plant->SetHiddenInGame(false);
			SetCollider(CylinderMesh, FVector(0.f, 0.f, 110.f * TS), FVector(0.7f * TS, 0.7f * TS, 2.2f * TS));
			break;
		}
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
		if (RockMeshes.Num() > 0)
		{
			// Scanned boulder, normalised to harvestable-node size; embedded ~15%
			// into the ground so it sits like a real rock on slopes.
			auto PlaceRock = [&](UStaticMeshComponent* Part, const FVector& OffsetXY, float TargetSize)
			{
				UStaticMesh* R = RockMeshes[Rng.RandRange(0, RockMeshes.Num() - 1)];
				const FBoxSphereBounds B = R->GetBounds();
				const float DiameterXY = 2.f * FMath::Max(B.BoxExtent.X, B.BoxExtent.Y);
				const float RS = TargetSize / FMath::Max(DiameterXY, 1.f);
				const float MinZ = B.Origin.Z - B.BoxExtent.Z;
				// Trace real ground at the offset — slopes make Z differ from the
				// node origin, which is what floated satellite rocks before.
				float RelZ = OffsetXY.Z;
				const FVector Origin = GetActorLocation();
				const FVector AtXY = Origin + OffsetXY;
				FHitResult Hit;
				if (GetWorld()->LineTraceSingleByChannel(Hit, FVector(AtXY.X, AtXY.Y, Origin.Z + 800.f), FVector(AtXY.X, AtXY.Y, Origin.Z - 800.f), ECC_WorldStatic))
				{
					RelZ = Hit.ImpactPoint.Z - Origin.Z;
				}
				const FVector Loc = FVector(OffsetXY.X, OffsetXY.Y, RelZ - MinZ * RS - 0.22f * 2.f * B.BoxExtent.Z * RS);
				const FRotator Tilt(Rng.FRandRange(-8.f, 8.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-8.f, 8.f));
				SetNativePart(Part, R, Loc, FVector(RS), Tilt);
			};
			PlaceRock(Mesh, FVector::ZeroVector, Rng.FRandRange(230.f, 460.f));
			if (Rng.FRand() < 0.6f)
			{
				PlaceRock(Canopy, Off(150, 40, 0), Rng.FRandRange(110.f, 210.f));
			}
			break;
		}
		const FLinearColor Stone = Shade(FLinearColor(0.2f, 0.19f, 0.18f));
		const FRotator Tilt(Rng.FRandRange(-12.f, 12.f), Yaw, Rng.FRandRange(-12.f, 12.f));
		SetPart(Mesh, SphereMesh, Off(0, 0, 35), FVector(2.4f, 1.8f, 1.3f) * S, Stone, Tilt, RockMaterial);
		SetPart(Canopy, SphereMesh, Off(95, 30, 20), FVector(1.4f, 1.6f, 0.9f) * S, Stone * 0.85f, Tilt, RockMaterial);
		break;
	}

	case ENodeVisual::Bush:
	{
		if (FernMeshes.Num() > 0)
		{
			// Scanned fern (fiber) + invisible collider
			const float FS = S * 1.6f;
			Plant->SetSkeletalMesh(FernMeshes[Rng.RandRange(0, FernMeshes.Num() - 1)]);
			Plant->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator(0.f, Yaw, 0.f));
			Plant->SetRelativeScale3D(FVector(FS));
			Plant->SetHiddenInGame(false);
			SetCollider(SphereMesh, FVector(0.f, 0.f, 45.f * FS), FVector(1.0f * FS, 1.0f * FS, 1.0f * FS));
			break;
		}
		const FLinearColor Leaf = Shade(FLinearColor(0.07f, 0.19f, 0.04f));
		SetPart(Mesh, SphereMesh, Off(0, 0, 38), FVector(1.3f, 1.3f, 1.0f) * S, Leaf);
		SetPart(Canopy, SphereMesh, Off(45, 20, 30), FVector(0.9f, 0.9f, 0.75f) * S, Leaf * 0.9f);
		SetPart(Canopy2, SphereMesh, Off(-40, -25, 28), FVector(0.8f, 0.8f, 0.7f) * S, Leaf * 1.1f);
		break;
	}
	}
}
