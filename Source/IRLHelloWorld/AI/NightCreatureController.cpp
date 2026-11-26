#include "AI/NightCreatureController.h"
#include "AI/NightCreature.h"
#include "Characters/SurvivalCharacter.h"
#include "Kismet/GameplayStatics.h"

void ANightCreatureController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
}

void ANightCreatureController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	TimeSinceRepath += DeltaTime;
	if (TimeSinceRepath < RepathInterval) return;
	TimeSinceRepath = 0.f;

	APawn* MyPawn = GetPawn();
	if (!MyPawn) return;

	AActor* Nearest = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();

	TArray<AActor*> Players;
	UGameplayStatics::GetAllActorsOfClass(this, ASurvivalCharacter::StaticClass(), Players);
	for (AActor* P : Players)
	{
		const float D = FVector::DistSquared(P->GetActorLocation(), MyPawn->GetActorLocation());
		if (D < BestDistSq)
		{
			BestDistSq = D;
			Nearest = P;
		}
	}

	if (Nearest)
	{
		if (BestDistSq > FMath::Square(150.f))
		{
			MoveToActor(Nearest, 100.f);
		}
		else if (ASurvivalCharacter* Victim = Cast<ASurvivalCharacter>(Nearest))
		{
			if (ANightCreature* Creature = Cast<ANightCreature>(MyPawn))
			{
				Victim->ApplyDamage(Creature->TouchDamage);
			}
		}
	}
}
