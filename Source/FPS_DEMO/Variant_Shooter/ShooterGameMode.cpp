// Copyright Epic Games, Inc. All Rights Reserved.


#include "Variant_Shooter/ShooterGameMode.h"
#include "ShooterUI.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"
#include "ShooterPlayerController.h"
#include "ShooterNPC.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"

AShooterGameMode::AShooterGameMode()
{
}

void AShooterGameMode::BeginPlay()
{
	Super::BeginPlay();

	// create the UI
	if ((ShooterUI = CreateWidget<UShooterUI>(UGameplayStatics::GetPlayerController(GetWorld(), 0), ShooterUIClass)))
	{
		ShooterUI->AddToViewport(0);
	}

	// create each additional local player.
	// Player 0 will be created automatically as part of regular game init
	for (int32 i = 2; i <= NumberOfLocalPlayers; ++i)
	{
		if (AShooterPlayerController* NewPlayer = Cast<AShooterPlayerController>(UGameplayStatics::CreatePlayer(GetWorld(), -1, true)))
		{
			NewPlayer->SetTeam(1 - (i % 2));
		}
	}

	SpawnTrainingTarget();
}

AActor* AShooterGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	// build the current player tag
	FName PlayerTag = FName(*FString::Printf(TEXT("Player%d"), CurrentPlayerStartAssignment));

	// find all player starts with the matching player tag
	TArray<AActor*> PlayerStarts;

	UGameplayStatics::GetAllActorsOfClassWithTag(GetWorld(), APlayerStart::StaticClass(), PlayerTag, PlayerStarts);

	// increment the player start assignment index
	++CurrentPlayerStartAssignment;

	// if no PlayerStarts were found, default to all PlayerStarts instead
	if (PlayerStarts.IsEmpty())
	{
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), APlayerStart::StaticClass(), PlayerStarts);
	}

	// have we found at least one PlayerStart?
	if (!PlayerStarts.IsEmpty())
	{
		return PlayerStarts[ FMath::RandRange(0, PlayerStarts.Num() - 1) ];
	}

	// no PlayerStarts in the level
	return nullptr;
}

void AShooterGameMode::IncrementTeamScore(uint8 TeamByte)
{
	// retrieve the team score if any
	int32 Score = 0;
	if (int32* FoundScore = TeamScores.Find(TeamByte))
	{
		Score = *FoundScore;
	}

	// increment the score for the given team
	++Score;
	TeamScores.Add(TeamByte, Score);

	// update the UI
	if (ShooterUI)
	{
		ShooterUI->BP_UpdateScore(TeamByte, Score);
	}
}

bool AShooterGameMode::ShouldSpawnEnemyNPCs() const
{
	// Level-placed NPC spawners are disabled while the single passive training target is active.
	return NumberOfLocalPlayers < 2 && !bSpawnTrainingTarget;
}

void AShooterGameMode::SpawnTrainingTarget()
{
	if (!bSpawnTrainingTarget || NumberOfLocalPlayers >= 2 || SpawnedTrainingTarget)
	{
		return;
	}

	TSubclassOf<AShooterNPC> TargetClass = TrainingTargetNPCClass;
	if (!TargetClass)
	{
		TargetClass = LoadClass<AShooterNPC>(nullptr, TEXT("/Game/Variant_Shooter/Blueprints/AI/BP_ShooterNPC.BP_ShooterNPC_C"));
	}

	if (!TargetClass)
	{
		return;
	}

	AActor* ReferenceActor = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	if (!ReferenceActor)
	{
		ReferenceActor = ChoosePlayerStart(UGameplayStatics::GetPlayerController(GetWorld(), 0));
	}

	if (!ReferenceActor)
	{
		return;
	}

	const FVector ReferenceLocation = ReferenceActor->GetActorLocation();
	const FVector SpawnLocation = ReferenceLocation + (ReferenceActor->GetActorForwardVector() * TrainingTargetDistance);
	const FRotator SpawnRotation = (ReferenceLocation - SpawnLocation).Rotation();
	const FTransform SpawnTransform(SpawnRotation, SpawnLocation);

	AShooterNPC* TargetNPC = GetWorld()->SpawnActorDeferred<AShooterNPC>(
		TargetClass,
		SpawnTransform,
		nullptr,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);

	if (!TargetNPC)
	{
		return;
	}

	TargetNPC->SetHealth(TrainingTargetHealth);
	TargetNPC->SetTeam(TrainingTargetTeam);
	TargetNPC->SetSpawnWeaponOnBeginPlay(false);
	TargetNPC->FinishSpawning(SpawnTransform);

	if (UCharacterMovementComponent* MovementComponent = TargetNPC->GetCharacterMovement())
	{
		MovementComponent->bRunPhysicsWithNoController = true;
		MovementComponent->SetMovementMode(MOVE_Walking);
		MovementComponent->StopMovementImmediately();
	}

	if (AController* TargetController = TargetNPC->GetController())
	{
		TargetController->UnPossess();
		TargetController->Destroy();
	}

	SpawnedTrainingTarget = TargetNPC;
}
