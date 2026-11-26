#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "Items/ItemTypes.h"
#include "SurvivalCharacter.generated.h"

class UCameraComponent;
class UInventoryComponent;
class UCraftingComponent;
class UInputMappingContext;
class UInputAction;
class ABuildablePiece;

UCLASS()
class IRLHELLOWORLD_API ASurvivalCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ASurvivalCharacter();

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

	// Components
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UInventoryComponent> Inventory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UCraftingComponent> Crafting;

	// Input assets — wired in the Blueprint child
	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UInputAction> BuildAction;

	// Input handlers
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Interact();
	void TryPlace();

	// Aim-at interaction. Server RPC executes on hit actor.
	AActor* GetInteractTarget(float& OutDistance) const;

	UFUNCTION(Server, Reliable)
	void ServerInteract(AActor* Target);

	// Build mode: held buildable item id → ghost → confirm place.
	UPROPERTY(EditDefaultsOnly, Category="Build")
	TSubclassOf<ABuildablePiece> BuildableClass;

	UPROPERTY(Replicated, BlueprintReadOnly, Category="Build")
	EItemId SelectedBuildItem = EItemId::None;

	UFUNCTION(BlueprintCallable, Category="Build")
	void SelectBuildItem(EItemId ItemId);

	UFUNCTION(Server, Reliable)
	void ServerPlaceBuildable(FVector Location, FRotator Rotation, EItemId ItemId);

	// Health (minimal — night wave)
	UPROPERTY(Replicated, BlueprintReadOnly, Category="Survival")
	float Health = 100.f;

public:
	UFUNCTION(BlueprintCallable, Category="Survival")
	void ApplyDamage(float Amount);
};
