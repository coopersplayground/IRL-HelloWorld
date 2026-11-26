#include "Building/BuildablePiece.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

ABuildablePiece::ABuildablePiece()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);

	FireLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FireLight"));
	FireLight->SetupAttachment(SceneRoot);
	FireLight->SetRelativeLocation(FVector(0.f, 0.f, 80.f));
	FireLight->SetLightColor(FLinearColor(1.f, 0.55f, 0.1f));
	FireLight->Intensity = 0.f;
	FireLight->AttenuationRadius = 1500.f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Mesh->SetStaticMesh(Cube.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMat.Succeeded())
	{
		BaseMaterial = BaseMat.Object;
	}
}

void ABuildablePiece::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABuildablePiece, OwningPlayer);
	DOREPLIFETIME(ABuildablePiece, PieceItemId);
}

void ABuildablePiece::SetPieceItemId(EItemId Id)
{
	PieceItemId = Id;
	ApplyLook();
}

void ABuildablePiece::OnRep_Piece()
{
	ApplyLook();
}

void ABuildablePiece::ApplyLook()
{
	const auto Wood = FLinearColor(0.45f, 0.3f, 0.12f);

	auto TintWood = [&](const FLinearColor& C)
	{
		if (BaseMaterial)
		{
			UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(BaseMaterial, this);
			Mat->SetVectorParameterValue("Color", C);
			Mesh->SetMaterial(0, Mat);
		}
	};

	switch (PieceItemId)
	{
	case EItemId::Foundation:
		Mesh->SetRelativeScale3D(FVector(2.2f, 2.2f, 0.3f));
		Mesh->SetRelativeLocation(FVector(0.f, 0.f, 15.f));
		FireLight->Intensity = 0.f;
		TintWood(Wood);
		break;
	case EItemId::Wall:
		Mesh->SetRelativeScale3D(FVector(2.2f, 0.3f, 2.2f));
		Mesh->SetRelativeLocation(FVector(0.f, 0.f, 110.f));
		FireLight->Intensity = 0.f;
		TintWood(Wood);
		break;
	case EItemId::Door:
		Mesh->SetRelativeScale3D(FVector(1.1f, 0.25f, 2.2f));
		Mesh->SetRelativeLocation(FVector(0.f, 0.f, 110.f));
		FireLight->Intensity = 0.f;
		TintWood(FLinearColor(0.55f, 0.4f, 0.2f));
		break;
	case EItemId::Campfire:
		Mesh->SetRelativeScale3D(FVector(0.5f, 0.5f, 0.4f));
		Mesh->SetRelativeLocation(FVector(0.f, 0.f, 20.f));
		FireLight->Intensity = 3000.f;
		TintWood(FLinearColor(0.9f, 0.4f, 0.05f));
		break;
	default:
		break;
	}
}
