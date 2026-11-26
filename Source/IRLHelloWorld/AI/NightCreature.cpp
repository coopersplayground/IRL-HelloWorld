#include "AI/NightCreature.h"
#include "Characters/SurvivalCharacter.h"

ANightCreature::ANightCreature()
{
	PrimaryActorTick.bCanEverTick = false;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bReplicates = true;
}

float ANightCreature::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	Health -= DamageAmount;
	if (Health <= 0.f) Destroy();
	return DamageAmount;
}
