#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "NightCreatureController.generated.h"

// Dumb-as-rocks seeker: walk at the nearest player, hit them.
// PoC only — real AI comes with M1.
UCLASS()
class IRLHELLOWORLD_API ANightCreatureController : public AAIController
{
	GENERATED_BODY()

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditDefaultsOnly, Category="AI")
	float RepathInterval = 0.5f;

private:
	float TimeSinceRepath = 0.f;
};
