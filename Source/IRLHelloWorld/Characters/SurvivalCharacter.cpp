#include "Characters/SurvivalCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/CraftingComponent.h"
#include "World/Interactable.h"
#include "World/ResourceNode.h"
#include "Building/BuildablePiece.h"
#include "Net/UnrealNetwork.h"

ASurvivalCharacter::ASurvivalCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetMesh());
	FirstPersonCamera->SetRelativeLocation(FVector(-10.f, 0.f, 60.f));
	FirstPersonCamera->bUsePawnControlRotation = true;

	// No visible body needed in first person; capsule handles collision.

	Inventory = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory"));
	Crafting = CreateDefaultSubobject<UCraftingComponent>(TEXT("Crafting"));

	BuildableClass = ABuildablePiece::StaticClass();
}

void ASurvivalCharacter::BeginPlay()
{
	Super::BeginPlay();
}

void ASurvivalCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis("MoveForward", this, &ASurvivalCharacter::MoveForward);
	PlayerInputComponent->BindAxis("MoveRight", this, &ASurvivalCharacter::MoveRight);
	PlayerInputComponent->BindAxis("Turn", this, &ASurvivalCharacter::Turn);
	PlayerInputComponent->BindAxis("LookUp", this, &ASurvivalCharacter::LookUp);

	PlayerInputComponent->BindAction("Jump", IE_Pressed, this, &ACharacter::Jump);
	PlayerInputComponent->BindAction("Jump", IE_Released, this, &ACharacter::StopJumping);
	PlayerInputComponent->BindAction("Interact", IE_Pressed, this, &ASurvivalCharacter::Interact);
	PlayerInputComponent->BindAction("Place", IE_Pressed, this, &ASurvivalCharacter::TryPlace);

	PlayerInputComponent->BindAction("SelectFoundation", IE_Pressed, this, &ASurvivalCharacter::SelectFoundation);
	PlayerInputComponent->BindAction("SelectWall", IE_Pressed, this, &ASurvivalCharacter::SelectWall);
	PlayerInputComponent->BindAction("SelectDoor", IE_Pressed, this, &ASurvivalCharacter::SelectDoor);
	PlayerInputComponent->BindAction("SelectCampfire", IE_Pressed, this, &ASurvivalCharacter::SelectCampfire);
}

void ASurvivalCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASurvivalCharacter, SelectedBuildItem);
	DOREPLIFETIME(ASurvivalCharacter, Health);
}

void ASurvivalCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (IsLocallyControlled()) DrawHUDText();
}

void ASurvivalCharacter::DrawHUDText() const
{
	if (!GEngine) return;

	FString Inv = FString::Printf(TEXT("HP %.0f | Wood %d | Stone %d | Fiber %d"),
		Health,
		Inventory ? Inventory->CountItem(EItemId::Wood) : 0,
		Inventory ? Inventory->CountItem(EItemId::Stone) : 0,
		Inventory ? Inventory->CountItem(EItemId::Fiber) : 0);

	if (SelectedBuildItem != EItemId::None)
	{
		Inv += FString::Printf(TEXT(" | Place: %s"), *UEnum::GetValueAsString(SelectedBuildItem));
	}
	if (Health <= 0.f) Inv += TEXT(" | DEAD");

	GEngine->AddOnScreenDebugMessage(1, 0.f, FColor::Green, Inv);
}

void ASurvivalCharacter::MoveForward(float Value) { AddMovementInput(GetActorForwardVector(), Value); }
void ASurvivalCharacter::MoveRight(float Value)   { AddMovementInput(GetActorRightVector(), Value); }
void ASurvivalCharacter::Turn(float Value)        { AddControllerYawInput(Value); }
void ASurvivalCharacter::LookUp(float Value)      { AddControllerPitchInput(Value); }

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
}

void ASurvivalCharacter::TryPlace()
{
	if (SelectedBuildItem == EItemId::None || !BuildableClass) return;

	FVector Start = FirstPersonCamera->GetComponentLocation();
	FVector End = Start + FirstPersonCamera->GetForwardVector() * 400.f;

	FHitResult Trace;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	FVector PlaceLoc = GetActorLocation() + GetActorForwardVector() * 300.f;
	if (GetWorld()->LineTraceSingleByChannel(Trace, Start, End, ECC_Visibility, Params))
	{
		PlaceLoc = Trace.ImpactPoint;
	}

	PlaceLoc = ABuildablePiece::SnapToGrid(PlaceLoc);
	ServerPlaceBuildable(PlaceLoc, FRotator::ZeroRotator, SelectedBuildItem);
}

static FItemStack MakeCost(EItemId Id, int32 Count)
{
	FItemStack S; S.ItemId = Id; S.Count = Count; return S;
}

void ASurvivalCharacter::ServerPlaceBuildable_Implementation(FVector Location, FRotator Rotation, EItemId ItemId)
{
	if (!BuildableClass || !Inventory) return;

	// Placement costs raw materials directly — PoC loop closes without
	// needing a separate crafting step.
	TArray<FItemStack> Cost;
	switch (ItemId)
	{
	case EItemId::Foundation: Cost = {MakeCost(EItemId::Wood, 4)}; break;
	case EItemId::Wall:       Cost = {MakeCost(EItemId::Wood, 3)}; break;
	case EItemId::Door:       Cost = {MakeCost(EItemId::Wood, 2)}; break;
	case EItemId::Campfire:   Cost = {MakeCost(EItemId::Wood, 3), MakeCost(EItemId::Stone, 2)}; break;
	default: return;
	}
	if (!Inventory->RemoveItems(Cost)) return;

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
