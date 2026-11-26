#include "GameMode/SurvivalGameMode.h"
#include "UI/SurvivalHUD.h"
#include "Characters/SurvivalCharacter.h"
#include "World/ResourceNode.h"
#include "NPC/TraderNPC.h"
#include "AI/NightCreature.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "Components/BrushComponent.h"

ASurvivalGameMode::ASurvivalGameMode()
{
	DefaultPawnClass = ASurvivalCharacter::StaticClass();
	HUDClass = ASurvivalHUD::StaticClass();
	ResourceNodeClass = AResourceNode::StaticClass();
	TraderClass = ATraderNPC::StaticClass();
	NightCreatureClass = ANightCreature::StaticClass();
}

void ASurvivalGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	SpawnWorldContent();
}

void ASurvivalGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (NightCreatureClass && DayLengthSeconds > 0.f)
	{
		GetWorldTimerManager().SetTimer(NightTimer, this, &ASurvivalGameMode::TriggerNightWave, DayLengthSeconds, false);
	}
}

float ASurvivalGameMode::FindGroundZ(const FVector& XY) const
{
	FHitResult Hit;
	const FVector Start(XY.X, XY.Y, 50000.f);
	const FVector End(XY.X, XY.Y, -50000.f);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_WorldStatic))
	{
		return Hit.ImpactPoint.Z;
	}
	return 0.f;
}

void ASurvivalGameMode::SpawnWorldContent()
{
	UWorld* World = GetWorld();
	if (!World) return;

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	// Ensure a PlayerStart exists so spawning works regardless of the template map
	const FVector SpawnXY(0.f, 0.f, 0.f);
	const FVector StartLoc(SpawnXY.X, SpawnXY.Y, FindGroundZ(SpawnXY) + 200.f);
	World->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), StartLoc, FRotator::ZeroRotator, Params);

	SpawnResourceNodes();
	SpawnNavBounds();

	// Trader near spawn — a squat yellowish cube is the PoC shopkeeper
	const FVector TraderXY(600.f, 0.f, 0.f);
	const FVector TraderLoc(TraderXY.X, TraderXY.Y, FindGroundZ(TraderXY) + 50.f);
	World->SpawnActor<APawn>(TraderClass, TraderLoc, FRotator::ZeroRotator, Params);
}

void ASurvivalGameMode::SpawnResourceNodes()
{
	if (!ResourceNodeClass) return;

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	auto SpawnRing = [&](int32 Count, EItemId Yield, const FVector& Scale, const FLinearColor& Color)
	{
		for (int32 i = 0; i < Count; ++i)
		{
			const float Angle = FMath::FRandRange(0.f, 2.f * PI);
			const float Radius = FMath::FRandRange(WorldRadiusMin, WorldRadius);
			const FVector XY(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0.f);
			const FVector Loc(XY.X, XY.Y, FindGroundZ(XY));

			if (AResourceNode* Node = GetWorld()->SpawnActor<AResourceNode>(ResourceNodeClass, Loc, FRotator::ZeroRotator, Params))
			{
				Node->YieldPerHit.ItemId = Yield;
				Node->YieldPerHit.Count = 1;
				Node->SetActorScale3D(Scale);
				Node->Tint(Color);
			}
		}
	};

	SpawnRing(TreeCount, EItemId::Wood, FVector(0.8f, 0.8f, 4.f), FLinearColor(0.15f, 0.55f, 0.15f));
	SpawnRing(RockCount, EItemId::Stone, FVector(2.f, 2.f, 1.2f), FLinearColor(0.35f, 0.35f, 0.4f));
}

void ASurvivalGameMode::SpawnNavBounds()
{
	// Night creatures need navmesh; runtime generation is enabled in DefaultEngine.ini
	if (ANavMeshBoundsVolume* Vol = GetWorld()->SpawnActor<ANavMeshBoundsVolume>())
	{
		Vol->SetActorScale3D(FVector(WorldRadius / 50.f));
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
