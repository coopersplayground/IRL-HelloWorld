#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SurvivalGameMode.generated.h"

// Server-only rules: night cycle, spawn waves, win/lose conditions.
// Exists ONLY on the server — GameMode never replicates.
UCLASS()
class IRLHELLOWORLD_API ASurvivalGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASurvivalGameMode();

protected:
	virtual void BeginPlay() override;

	// Simple day/night driven spawner for the PoC night wave.
	UPROPERTY(EditDefaultsOnly, Category="Night")
	TSubclassOf<APawn> NightCreatureClass;

	UPROPERTY(EditDefaultsOnly, Category="Night")
	float DayLengthSeconds = 300.f;

	UPROPERTY(EditDefaultsOnly, Category="Night")
	int32 NightWaveCount = 5;

	FTimerHandle NightTimer;

	void TriggerNightWave();
};
