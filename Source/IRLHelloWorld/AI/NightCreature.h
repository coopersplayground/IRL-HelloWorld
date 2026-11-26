#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "NightCreature.generated.h"

class UStaticMeshComponent;

UCLASS()
class IRLHELLOWORLD_API ANightCreature : public ACharacter
{
	GENERATED_BODY()

public:
	ANightCreature();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(EditDefaultsOnly, Category="Combat")
	float TouchDamage = 10.f;

	UPROPERTY(EditDefaultsOnly, Category="Combat")
	float Health = 50.f;

	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;
};
