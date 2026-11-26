#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Items/ItemTypes.h"
#include "SurvivalCharacter.generated.h"

class UCameraComponent;
class UInventoryComponent;
class UCraftingComponent;
class ABuildablePiece;

UCLASS()
class IRLHELLOWORLD_API ASurvivalCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ASurvivalCharacter();

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	void DrawHUDText() const;

	// Components
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UInventoryComponent> Inventory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UCraftingComponent> Crafting;

	// Input handlers (bound via DefaultInput.ini legacy mappings)
	void MoveForward(float Value);
	void MoveRight(float Value);
	void Turn(float Value);
	void LookUp(float Value);
	void Interact();
	void TryPlace();
	void SelectFoundation() { SelectBuildItem(EItemId::Foundation); }
	void SelectWall()       { SelectBuildItem(EItemId::Wall); }
	void SelectDoor()       { SelectBuildItem(EItemId::Door); }
	void SelectCampfire()   { SelectBuildItem(EItemId::Campfire); }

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
