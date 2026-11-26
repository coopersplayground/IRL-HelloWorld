#include "GameMode/SurvivalGameMode.h"
#include "Characters/SurvivalCharacter.h"
#include "Kismet/GameplayStatics.h"

ASurvivalGameMode::ASurvivalGameMode()
{
	DefaultPawnClass = ASurvivalCharacter::StaticClass();
}

void ASurvivalGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (NightCreatureClass && DayLengthSeconds > 0.f)
	{
		GetWorldTimerManager().SetTimer(NightTimer, this, &ASurvivalGameMode::TriggerNightWave, DayLengthSeconds, false);
	}
}

void ASurvivalGameMode::TriggerNightWave()
{
	if (!NightCreatureClass) return;

	TArray<AActor*> Players;
	UGameplayStatics::GetAllActorsOfClass(this, ASurvivalCharacter::StaticClass(), Players);

	for (AActor* Player : Players)
	{
		for (int32 i = 0; i < NightWaveCount; ++i)
		{
			const FVector SpawnLoc = Player->GetActorLocation() +
				FVector(FMath::FRandRange(-2000.f, 2000.f), FMath::FRandRange(-2000.f, 2000.f), 500.f);

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			GetWorld()->SpawnActor<APawn>(NightCreatureClass, SpawnLoc, FRotator::ZeroRotator, Params);
		}
	}
}
