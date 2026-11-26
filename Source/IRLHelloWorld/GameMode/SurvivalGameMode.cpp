#include "GameMode/SurvivalGameMode.h"
#include "UI/SurvivalHUD.h"
#include "Characters/SurvivalCharacter.h"
#include "World/ResourceNode.h"
#include "World/TerrainActor.h"
#include "NPC/TraderNPC.h"
#include "AI/NightCreature.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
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
	SpawnDecor(Terrain);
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

// Non-harvestable set dressing: scanned rocks, coast trees and shrubs placed by
// height band — beach rocks straddle the waterline, boulders sit inland.
// Positions come from the analytic terrain height, so nothing lands on a prop.
void ASurvivalGameMode::SpawnDecor(ATerrainActor* Terrain)
{
	UWorld* World = GetWorld();
	if (!World || !Terrain) return;

	struct FDecorMesh
	{
		const TCHAR* Path;
		float MinZ, MaxZ;   // authored bounds at scale 1, for ground embedding
		float BaseScale;
	};

	static const FDecorMesh BeachRocks[] = {
		{ TEXT("/Game/Fab/Megascans/3D/Nordic_Beach_Rocks_ulznddxva/Medium/ulznddxva_tier_2/StaticMeshes/ulznddxva_tier_2.ulznddxva_tier_2"), -2.f, 81.f, 1.f },
		{ TEXT("/Game/Fab/Megascans/3D/Nordic_Beach_Rocks_vcxmcjoqa/Medium/vcxmcjoqa_tier_2/StaticMeshes/vcxmcjoqa_tier_2.vcxmcjoqa_tier_2"), -5.f, 88.f, 1.f },
		{ TEXT("/Game/Fab/Megascans/3D/Nordic_Beach_Rocks_vepkcelqx/Medium/vepkcelqx_tier_2/StaticMeshes/vepkcelqx_tier_2.vepkcelqx_tier_2"), -4.f, 236.f, 0.7f },
		{ TEXT("/Game/Fab/Megascans/3D/Thai_Beach_Rocks_ueopcguga/Medium/ueopcguga_tier_2/StaticMeshes/ueopcguga_tier_2.ueopcguga_tier_2"), -1.f, 28.f, 2.f },
		{ TEXT("/Game/Fab/Megascans/3D/Granite_Rocks_pfyss/Medium/pfyss_tier_2/StaticMeshes/pfyss_tier_2.pfyss_tier_2"), -2.f, 29.f, 2.5f },
	};
	static const FDecorMesh Boulders[] = {
		{ TEXT("/Game/Fab/Megascans/3D/Mossy_Rocks_tixjbfdfa/Medium/tixjbfdfa_tier_2/StaticMeshes/tixjbfdfa_tier_2.tixjbfdfa_tier_2"), -1.f, 28.f, 3.f },
		{ TEXT("/Game/Fab/Megascans/3D/Mossy_Rocks_tjmudcfda/Medium/tjmudcfda_tier_2/StaticMeshes/tjmudcfda_tier_2.tjmudcfda_tier_2"), -5.f, 23.f, 3.f },
		{ TEXT("/Game/Fab/Megascans/3D/Volcanic_Dolerite_Rocks_qhEee/Medium/qhEee_tier_2/StaticMeshes/qhEee_tier_2.qhEee_tier_2"), -10.f, 62.f, 1.5f },
		{ TEXT("/Game/Fab/Megascans/3D/Volcanic_Dolerite_Rocks_qhEgj/Medium/qhEgj_tier_2/StaticMeshes/qhEgj_tier_2.qhEgj_tier_2"), -1.f, 81.f, 1.5f },
		{ TEXT("/Game/Fab/Quarry_Rocks/quarry_rocks/StaticMeshes/quarry_rocks.quarry_rocks"), -128.f, 395.f, 0.35f },
	};
	static const FDecorMesh Stones[] = {
		{ TEXT("/Game/Fab/Megascans/3D/Granite_Rocks_pfyss/Medium/pfyss_tier_2/StaticMeshes/pfyss_tier_2.pfyss_tier_2"), -2.f, 29.f, 1.f },
		{ TEXT("/Game/Fab/Megascans/3D/Thai_Beach_Rocks_ueopcguga/Medium/ueopcguga_tier_2/StaticMeshes/ueopcguga_tier_2.ueopcguga_tier_2"), -1.f, 28.f, 0.8f },
		{ TEXT("/Game/Fab/Megascans/3D/Mossy_Rocks_tixjbfdfa/Medium/tixjbfdfa_tier_2/StaticMeshes/tixjbfdfa_tier_2.tixjbfdfa_tier_2"), -1.f, 28.f, 0.7f },
	};
	static const FDecorMesh CoastTrees[] = {
		{ TEXT("/Game/YongmeoriCoast/Mesh/Foliage/SM_YMC_Tree_02.SM_YMC_Tree_02"), -2.f, 453.f, 1.3f },
	};
	static const FDecorMesh Shrubs[] = {
		{ TEXT("/Game/YongmeoriCoast/Mesh/Foliage/SM_YMC_Bush_01_Large.SM_YMC_Bush_01_Large"), 0.f, 324.f, 1.f },
		{ TEXT("/Game/YongmeoriCoast/Mesh/Foliage/SM_YMC_Bush_01_Medium.SM_YMC_Bush_01_Medium"), 0.f, 259.f, 1.2f },
		{ TEXT("/Game/YongmeoriCoast/Mesh/Foliage/SM_YMC_Bush_02_A.SM_YMC_Bush_02_A"), 0.f, 234.f, 1.2f },
		{ TEXT("/Game/YongmeoriCoast/Mesh/Foliage/SM_YMC_Bush_02_C.SM_YMC_Bush_02_C"), 0.f, 168.f, 1.5f },
		{ TEXT("/Game/YongmeoriCoast/Mesh/Foliage/SM_YMC_Bush_02_E.SM_YMC_Bush_02_E"), 0.f, 102.f, 1.8f },
	};

	FRandomStream Rng(777); // fixed seed: same island dressing every session
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	auto Scatter = [&](const FDecorMesh* Set, int32 SetNum, int32 Count,
		float GroundZMin, float GroundZMax, float ScaleMin, float ScaleMax)
	{
		TArray<const FDecorMesh*> Descs;
		TArray<UStaticMesh*> Meshes;
		for (int32 m = 0; m < SetNum; ++m)
		{
			if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, Set[m].Path, nullptr, LOAD_NoWarn | LOAD_Quiet))
			{
				Descs.Add(&Set[m]);
				Meshes.Add(M);
			}
		}
		if (Meshes.Num() == 0) return;

		for (int32 i = 0; i < Count; ++i)
		{
			FVector Loc = FVector::ZeroVector;
			bool bOk = false;
			for (int32 Try = 0; Try < 16; ++Try)
			{
				const float Angle = Rng.FRandRange(0.f, 2.f * PI);
				const float Radius = Rng.FRandRange(WorldRadiusMin * 0.5f, WorldRadius);
				const float X = FMath::Cos(Angle) * Radius, Y = FMath::Sin(Angle) * Radius;
				const float Z = Terrain->HeightAtWorld(X, Y);
				if (Z >= GroundZMin && Z <= GroundZMax)
				{
					Loc = FVector(X, Y, Z);
					bOk = true;
					break;
				}
			}
			if (!bOk) continue;

			const int32 Pick = Rng.RandRange(0, Meshes.Num() - 1);
			const FDecorMesh& D = *Descs[Pick];
			const float S = D.BaseScale * Rng.FRandRange(ScaleMin, ScaleMax);

			// Sit on the LOWEST ground under the footprint, then sink 22% — a rock
			// embedded at its center point hangs off the downhill edge on slopes,
			// and a bounds-bottom vertex is usually a thin shard below the visible bulk.
			const float FootR = FMath::Max(Meshes[Pick]->GetBounds().BoxExtent.X, Meshes[Pick]->GetBounds().BoxExtent.Y) * S * 0.5f;
			float MinG = Loc.Z;
			for (int32 k = 0; k < 8; ++k)
			{
				const float A = k * PI * 0.25f;
				MinG = FMath::Min(MinG, Terrain->HeightAtWorld(Loc.X + FMath::Cos(A) * FootR, Loc.Y + FMath::Sin(A) * FootR));
			}
			Loc.Z = MinG - D.MinZ * S - 0.22f * (D.MaxZ - D.MinZ) * S;
			const FRotator Rot(Rng.FRandRange(-6.f, 6.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-6.f, 6.f));

			if (AStaticMeshActor* A = World->SpawnActor<AStaticMeshActor>(Loc, Rot, Params))
			{
				A->SetReplicates(true);
				A->SetActorScale3D(FVector(S));
				if (UStaticMeshComponent* C = A->GetStaticMeshComponent())
				{
					C->SetMobility(EComponentMobility::Static);
					C->SetStaticMesh(Meshes[Pick]);
				}
			}
		}
	};

	// Beach rocks: straddle the waterline (sea level ~35uu), some half-submerged
	Scatter(BeachRocks, UE_ARRAY_COUNT(BeachRocks), 55, -140.f, 130.f, 0.8f, 1.9f);
	// Boulders: inland hills
	Scatter(Boulders, UE_ARRAY_COUNT(Boulders), 40, 150.f, 100000.f, 0.9f, 2.2f);
	// Stones: small scatter everywhere above the beach
	Scatter(Stones, UE_ARRAY_COUNT(Stones), 70, 60.f, 100000.f, 0.7f, 1.6f);
	// Windswept trees: just above the beach band
	Scatter(CoastTrees, UE_ARRAY_COUNT(CoastTrees), 14, 140.f, 650.f, 1.0f, 1.8f);
	// Shrubs: inland ground cover
	Scatter(Shrubs, UE_ARRAY_COUNT(Shrubs), 40, 150.f, 100000.f, 0.8f, 1.6f);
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
