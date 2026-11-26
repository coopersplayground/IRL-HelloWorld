#include "Characters/SurvivalCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/CraftingComponent.h"
#include "World/Interactable.h"
#include "World/ResourceNode.h"
#include "Building/BuildablePiece.h"
#include "GameMode/SurvivalGameMode.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimInstance.h"
#include "Net/UnrealNetwork.h"

ASurvivalCharacter::ASurvivalCharacter()
{
	PrimaryActorTick.bCanEverTick = true; // procedural tool swing

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(10.f, 0.f, 64.f));
	FirstPersonCamera->bUsePawnControlRotation = true;

	// Animated human body (UE mannequin). Other players see it; the owner
	// doesn't (first person) but still casts its shadow.
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> BodyMesh(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	static ConstructorHelpers::FClassFinder<UAnimInstance> BodyAnim(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
	USkeletalMeshComponent* Body = GetMesh();
	if (BodyMesh.Succeeded()) Body->SetSkeletalMesh(BodyMesh.Object);
	if (BodyAnim.Succeeded()) Body->SetAnimInstanceClass(BodyAnim.Class);
	Body->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -89.f), FRotator(0.f, -90.f, 0.f));
	Body->SetOwnerNoSee(true);
	Body->bCastHiddenShadow = true;

	Inventory = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory"));
	Crafting = CreateDefaultSubobject<UCraftingComponent>(TEXT("Crafting"));

	// First-person pickaxe — lower-right of the view like a held tool.
	// Mesh assigned in BeginPlay (third-party asset; see LoadOptionalAssets note).
	Tool = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Tool"));
	Tool->SetupAttachment(FirstPersonCamera);
	Tool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Tool->SetOnlyOwnerSee(true);
	ToolRestLoc = FVector(45.f, 36.f, -40.f);
	ToolRestRot = FRotator(25.f, -62.f, -100.f);
	Tool->SetRelativeScale3D(FVector(0.6f));
	Tool->SetRelativeLocationAndRotation(ToolRestLoc, ToolRestRot);

	// Third-person copy in the hand — other players see you holding it.
	// Handle axis (mesh X) runs through the fist, head forward of the hand.
	ToolTP = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ToolTP"));
	ToolTP->SetupAttachment(GetMesh(), TEXT("hand_r"));
	ToolTP->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ToolTP->SetOwnerNoSee(true);
	ToolTPRestRot = FRotator(-90.f, 0.f, 90.f);
	ToolTP->SetRelativeLocationAndRotation(FVector(-8.f, 3.f, 3.f), ToolTPRestRot);

	BuildableClass = ABuildablePiece::StaticClass();
}

void ASurvivalCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Scanned pickaxe (Megascans) — loaded at play time like the other
	// third-party assets; plugin modules aren't up during CDO construction.
	if (UStaticMesh* Axe = LoadObject<UStaticMesh>(nullptr,
		TEXT("/Game/Fab/Megascans/3D/Pick_Axe_wlkkdfz/Medium/wlkkdfz_tier_2/StaticMeshes/wlkkdfz_tier_2.wlkkdfz_tier_2"),
		nullptr, LOAD_NoWarn | LOAD_Quiet))
	{
		Tool->SetStaticMesh(Axe);
		ToolTP->SetStaticMesh(Axe);
	}
	else
	{
		Tool->SetHiddenInGame(true);
		ToolTP->SetHiddenInGame(true);
	}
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
	PlayerInputComponent->BindAction("ForceNight", IE_Pressed, this, &ASurvivalCharacter::ForceNight);
}

void ASurvivalCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASurvivalCharacter, SelectedBuildItem);
	DOREPLIFETIME(ASurvivalCharacter, Health);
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

// Procedural pickaxe swing — raise, chop down past rest, ease back.
// Total 0.55s; the strike lands at T=0.5 (ServerInteract fires there).
void ASurvivalCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (SwingTime < 0.f) return;

	SwingTime += DeltaSeconds;
	constexpr float Duration = 0.55f;
	const float T = SwingTime / Duration;
	if (T >= 1.f)
	{
		SwingTime = -1.f;
		PendingInteractTarget = nullptr;
		Tool->SetRelativeLocationAndRotation(ToolRestLoc, ToolRestRot);
		ToolTP->SetRelativeRotation(ToolTPRestRot);
		return;
	}

	float Pitch;
	if (T < 0.30f)       Pitch = 60.f * (T / 0.30f);                           // windup
	else if (T < 0.55f)  Pitch = 60.f - 160.f * ((T - 0.30f) / 0.25f);         // strike
	else                 Pitch = -100.f * (1.f - (T - 0.55f) / 0.45f);         // recover
	const float Push = (T >= 0.30f && T < 0.7f) ? FMath::Sin((T - 0.30f) / 0.4f * PI) * 20.f : 0.f;

	Tool->SetRelativeRotation(ToolRestRot + FRotator(Pitch, 0.f, 0.f));
	Tool->SetRelativeLocation(ToolRestLoc + FVector(Push, 0.f, -Push * 0.4f));

	// The in-hand copy swings around the wrist so other players see the chop too
	ToolTP->SetRelativeRotation(FRotator(ToolTPRestRot.Pitch + Pitch, ToolTPRestRot.Yaw, ToolTPRestRot.Roll));

	if (!bSwingStruck && T >= 0.5f)
	{
		bSwingStruck = true;
		ServerInteract(PendingInteractTarget.Get());
	}
}

void ASurvivalCharacter::StartSwing(AActor* Target)
{
	if (SwingTime >= 0.f) return; // already mid-swing
	SwingTime = 0.f;
	bSwingStruck = false;
	PendingInteractTarget = Target;
}

void ASurvivalCharacter::Interact()
{
	float Dist;
	AActor* Target = GetInteractTarget(Dist);
	if (Target && Target->Implements<UInteractable>())
	{
		StartSwing(Target);
	}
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
	if (SelectedBuildItem == EItemId::None)
	{
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Orange, TEXT("Select a piece first (1-4)"));
		return;
	}
	if (!BuildableClass) return;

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
		Piece->SetPieceItemId(ItemId);
		Piece->SetOwningPlayer(GetPlayerState());
	}
}

void ASurvivalCharacter::ApplyDamage(float Amount)
{
	if (!HasAuthority()) return;
	Health = FMath::Max(0.f, Health - Amount);
}

void ASurvivalCharacter::ForceNight()
{
	ServerForceNight();
}

void ASurvivalCharacter::ServerForceNight_Implementation()
{
	if (ASurvivalGameMode* GM = GetWorld()->GetAuthGameMode<ASurvivalGameMode>())
	{
		GM->TriggerNightWave();
	}
}
