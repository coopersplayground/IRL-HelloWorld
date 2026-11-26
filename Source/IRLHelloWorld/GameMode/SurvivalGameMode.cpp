#include "GameMode/SurvivalGameMode.h"
#include "UI/SurvivalHUD.h"
#include "Characters/SurvivalCharacter.h"
#include "World/ResourceNode.h"
#include "World/TerrainActor.h"
#include "NPC/TraderNPC.h"
#include "AI/NightCreature.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "EngineUtils.h"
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

	// Debug: launch with -IRLShot to auto-capture a screenshot a few seconds in
	if (FParse::Param(FCommandLine::Get(), TEXT("IRLShot")))
	{
		float ShotDelay = 12.f;
		FParse::Value(FCommandLine::Get(), TEXT("IRLShotDelay="), ShotDelay);
		FTimerHandle ShotTimer;
		GetWorldTimerManager().SetTimer(ShotTimer, [this]()
		{
			if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
			{
				extern ENGINE_API float GAverageFPS;
				UE_LOG(LogTemp, Display, TEXT("IRLShot average FPS: %.0f"), GAverageFPS);
				PC->ConsoleCommand(TEXT("HighResShot 1280x720"));
			}
		}, ShotDelay, false);

		// Optional viewpoint: -IRLShotAt=X,Y,Yaw,Pitch
		FString At;
		TArray<FString> Parts;
		if (FParse::Value(FCommandLine::Get(), TEXT("IRLShotAt="), At, false) && At.ParseIntoArray(Parts, TEXT(",")) == 4)
		{
			const FVector XY(FCString::Atof(*Parts[0]), FCString::Atof(*Parts[1]), 0.f);
			const FRotator Rot(FCString::Atof(*Parts[3]), FCString::Atof(*Parts[2]), 0.f);
			FTimerHandle MoveTimer;
			GetWorldTimerManager().SetTimer(MoveTimer, [this, XY, Rot]()
			{
				APlayerController* PC = GetWorld()->GetFirstPlayerController();
				if (PC && PC->GetPawn())
				{
					PC->GetPawn()->SetActorLocation(FVector(XY.X, XY.Y, FindGroundZ(XY) + 120.f));
					PC->SetControlRotation(Rot);
					// Real mouse/keyboard would otherwise drift the capture viewpoint
					PC->SetIgnoreLookInput(true);
					PC->SetIgnoreMoveInput(true);
				}
			}, 6.f, false);
		}
	}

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
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; // exact placement on traced ground — Adjust pushes meshes up out of the terrain

	// Remove the template map's own PlayerStarts so spawns land on the island pad
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		It->Destroy();
	}

	// Terrain first — everything below traces down onto it for placement.
	// Generate() is called directly because BeginPlay hasn't run yet (InitGame).
	ATerrainActor* Terrain = World->SpawnActor<ATerrainActor>(ATerrainActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (Terrain) Terrain->Generate();

	// Ensure a PlayerStart exists so spawning works regardless of the template map
	const FVector SpawnXY(0.f, 0.f, 0.f);
	const FVector StartLoc(SpawnXY.X, SpawnXY.Y, FindGroundZ(SpawnXY) + 200.f);
	World->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), StartLoc, FRotator::ZeroRotator, Params);

	SpawnResourceNodes();
	SpawnNavBounds();

	// Trader near spawn — a squat yellowish cube is the PoC shopkeeper
	const FVector TraderXY(600.f, 0.f, 0.f);
	const FVector TraderLoc(TraderXY.X, TraderXY.Y, FindGroundZ(TraderXY) + 90.f);
	World->SpawnActor<APawn>(TraderClass, TraderLoc, FRotator(0.f, 180.f, 0.f), Params);
}

void ASurvivalGameMode::SpawnResourceNodes()
{
	if (!ResourceNodeClass) return;

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// Fixed seed: the same island layout every session
	FRandomStream Rng(2024);

	auto SpawnRing = [&](int32 Count, EItemId Yield, ENodeVisual Visual)
	{
		for (int32 i = 0; i < Count; ++i)
		{
			// Re-roll positions that land in the sea or on the beach
			FVector Loc = FVector::ZeroVector;
			for (int32 Try = 0; Try < 10; ++Try)
			{
				const float Angle = Rng.FRandRange(0.f, 2.f * PI);
				const float Radius = Rng.FRandRange(WorldRadiusMin, WorldRadius);
				const FVector XY(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0.f);
				Loc = FVector(XY.X, XY.Y, FindGroundZ(XY));
				if (Loc.Z > 130.f) break;
			}
			if (Loc.Z <= 130.f) continue;

			if (AResourceNode* Node = GetWorld()->SpawnActor<AResourceNode>(ResourceNodeClass, Loc, FRotator::ZeroRotator, Params))
			{
				Node->YieldPerHit.ItemId = Yield;
				Node->YieldPerHit.Count = 1;
				Node->SetVisual(Visual);
			}
		}
	};

	SpawnRing(TreeCount, EItemId::Wood, ENodeVisual::Tree);
	SpawnRing(RockCount, EItemId::Stone, ENodeVisual::Rock);
	SpawnRing(BushCount, EItemId::Fiber, ENodeVisual::Bush);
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
