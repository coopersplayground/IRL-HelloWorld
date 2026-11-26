#include "Characters/SurvivalCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/CraftingComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "World/Interactable.h"
#include "World/ResourceNode.h"
#include "Building/BuildablePiece.h"
#include "Net/UnrealNetwork.h"

ASurvivalCharacter::ASurvivalCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetMesh());
	FirstPersonCamera->SetRelativeLocation(FVector(-10.f, 0.f, 60.f));
	FirstPersonCamera->bUsePawnControlRotation = true;

	Inventory = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory"));
	Crafting = CreateDefaultSubobject<UCraftingComponent>(TEXT("Crafting"));
}

void ASurvivalCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsys =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Subsys->AddMappingContext(DefaultMappingContext, 0);
		}
	}
}

void ASurvivalCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASurvivalCharacter::Move);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASurvivalCharacter::Look);
	Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
	Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	Input->BindAction(InteractAction, ETriggerEvent::Started, this, &ASurvivalCharacter::Interact);
	Input->BindAction(BuildAction, ETriggerEvent::Started, this, &ASurvivalCharacter::TryPlace);
}

void ASurvivalCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASurvivalCharacter, SelectedBuildItem);
	DOREPLIFETIME(ASurvivalCharacter, Health);
}

void ASurvivalCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddMovementInput(GetActorForwardVector(), Axis.Y);
	AddMovementInput(GetActorRightVector(), Axis.X);
}

void ASurvivalCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

AActor* ASurvivalCharacter::GetInteractTarget(float& OutDistance) const
{
	OutDistance = 0.f;

	FVector Start = FirstPersonCamera->GetComponentLocation();
	FVector End = Start + FirstPersonCamera->GetForwardVector() * 400.f;

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		OutDistance = Hit.Distance;
		return Hit.GetActor();
	}
	return nullptr;
}

void ASurvivalCharacter::Interact()
{
	float Dist;
	ServerInteract(GetInteractTarget(Dist));
}

void ASurvivalCharacter::ServerInteract_Implementation(AActor* Target)
{
	if (!Target || !Target->Implements<UInteractable>()) return;

	const float MaxRange = 450.f;
	if (FVector::DistSquared(Target->GetActorLocation(), GetActorLocation()) > MaxRange * MaxRange) return;

	IInteractable::Execute_Interact(Target, this);
}

void ASurvivalCharacter::SelectBuildItem(EItemId ItemId)
{
	SelectedBuildItem = ItemId;
	if (!HasAuthority())
	{
		// Locally predicted display only; server copy authoritative
	}
}

void ASurvivalCharacter::TryPlace()
{
	if (SelectedBuildItem == EItemId::None || !BuildableClass) return;

	float Dist;
	AActor* Hit = GetInteractTarget(Dist);

	FVector PlaceLoc;
	if (Hit)
	{
		FVector Start = FirstPersonCamera->GetComponentLocation();
		FVector End = Start + FirstPersonCamera->GetForwardVector() * Dist;
		FHitResult Trace;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(this);
		if (GetWorld()->LineTraceSingleByChannel(Trace, Start, End, ECC_Visibility, Params))
		{
			PlaceLoc = Trace.ImpactPoint;
		}
	}
	else
	{
		PlaceLoc = GetActorLocation() + GetActorForwardVector() * 300.f;
	}

	PlaceLoc = ABuildablePiece::SnapToGrid(PlaceLoc);
	ServerPlaceBuildable(PlaceLoc, GetActorRotation(), SelectedBuildItem);
}

void ASurvivalCharacter::ServerPlaceBuildable_Implementation(FVector Location, FRotator Rotation, EItemId ItemId)
{
	if (!BuildableClass || !Inventory) return;

	FItemStack Cost;
	Cost.ItemId = ItemId;
	Cost.Count = 1;
	if (!Inventory->RemoveItems({Cost})) return;

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (ABuildablePiece* Piece = GetWorld()->SpawnActor<ABuildablePiece>(BuildableClass, Location, Rotation, Params))
	{
		Piece->SetOwningPlayer(GetPlayerState());
	}
}

void ASurvivalCharacter::ApplyDamage(float Amount)
{
	if (!HasAuthority()) return;
	Health = FMath::Max(0.f, Health - Amount);
}
