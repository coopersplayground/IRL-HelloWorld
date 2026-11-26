#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SurvivalGameMode.generated.h"

class ANavMeshBoundsVolume;

// Server-only rules: world population, night cycle, spawn waves.
// Exists ONLY on the server — GameMode never replicates.
UCLASS()
class IRLHELLOWORLD_API ASurvivalGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASurvivalGameMode();

protected:
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void BeginPlay() override;

	// "Build while they play" — the world is populated by server code,
	// not hand-placed actors. Same pattern scales to region growth later.
	void SpawnWorldContent();

	UPROPERTY(EditDefaultsOnly, Category="World")
	TSubclassOf<AActor> ResourceNodeClass;

	UPROPERTY(EditDefaultsOnly, Category="World")
	TSubclassOf<APawn> TraderClass;

	UPROPERTY(EditDefaultsOnly, Category="World")
	int32 TreeCount = 60;

	UPROPERTY(EditDefaultsOnly, Category="World")
	int32 RockCount = 30;

	UPROPERTY(EditDefaultsOnly, Category="World")
	int32 BushCount = 35;

	UPROPERTY(EditDefaultsOnly, Category="World")
	float WorldRadius = 8000.f;   // spread across the 192m island

	UPROPERTY(EditDefaultsOnly, Category="World")
	float WorldRadiusMin = 1200.f; // clear of the 25m spawn pad

	// Simple day/night driven spawner for the PoC night wave.
	UPROPERTY(EditDefaultsOnly, Category="Night")
	TSubclassOf<APawn> NightCreatureClass;

	UPROPERTY(EditDefaultsOnly, Category="Night")
	float DayLengthSeconds = 300.f;

	UPROPERTY(EditDefaultsOnly, Category="Night")
	int32 NightWaveCount = 5;

	FTimerHandle NightTimer;

public:
	// Debug: force the wave now (bound to N for playtests)
	void TriggerNightWave();

private:
	float FindGroundZ(const FVector& XY) const;
	void SpawnResourceNodes();
	void SpawnDecor(class ATerrainActor* Terrain);
	void SpawnNavBounds();
};
