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

	// Components (public for HUD read access)
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UInventoryComponent> Inventory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UCraftingComponent> Crafting;

	UPROPERTY(Replicated, BlueprintReadOnly, Category="Build")
	EItemId SelectedBuildItem = EItemId::None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category="Survival")
	float Health = 100.f;

	UFUNCTION(BlueprintCallable, Category="Survival")
	void ApplyDamage(float Amount);

	UFUNCTION(BlueprintCallable, Category="Build")
	void SelectBuildItem(EItemId ItemId);

protected:
	virtual void BeginPlay() override;

	// First-person pickaxe on the camera — only the owner sees this copy.
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Tool;

	// Same tool in the mannequin's hand — hidden from the owner, visible to
	// other players (third person).
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> ToolTP;

	// Procedural swing: windup → strike → recover. The harvest lands when
	// the swing crosses the impact point, not on the key press.
	float SwingTime = -1.f;
	bool bSwingStruck = false;
	TWeakObjectPtr<AActor> PendingInteractTarget;
	void StartSwing(AActor* Target);
	FVector ToolRestLoc;
	FRotator ToolRestRot;
	FRotator ToolTPRestRot;

	// Input handlers (bound via DefaultInput.ini legacy mappings)
	void MoveForward(float Value);
	void MoveRight(float Value);
	void Turn(float Value);
	void LookUp(float Value);
	void Interact();
	void TryPlace();
	void ForceNight();
	void SelectFoundation() { SelectBuildItem(EItemId::Foundation); }
	void SelectWall()       { SelectBuildItem(EItemId::Wall); }
	void SelectDoor()       { SelectBuildItem(EItemId::Door); }
	void SelectCampfire()   { SelectBuildItem(EItemId::Campfire); }

	AActor* GetInteractTarget(float& OutDistance) const;

	UFUNCTION(Server, Reliable)
	void ServerInteract(AActor* Target);

	UPROPERTY(EditDefaultsOnly, Category="Build")
	TSubclassOf<ABuildablePiece> BuildableClass;

	UFUNCTION(Server, Reliable)
	void ServerPlaceBuildable(FVector Location, FRotator Rotation, EItemId ItemId);

	UFUNCTION(Server, Reliable)
	void ServerForceNight();
};
