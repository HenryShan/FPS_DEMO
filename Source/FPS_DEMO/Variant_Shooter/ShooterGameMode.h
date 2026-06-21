// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ShooterGameMode.generated.h"

class AShooterNPC;
class UShooterUI;

/**
 *  Simple GameMode for a first person shooter game
 *  Manages game UI
 *  Keeps track of team scores
 */
UCLASS(abstract)
class FPS_DEMO_API AShooterGameMode : public AGameModeBase
{
	GENERATED_BODY()
	
protected:

	/** Type of UI widget to spawn */
	UPROPERTY(EditAnywhere, Category="Shooter")
	TSubclassOf<UShooterUI> ShooterUIClass;

	/** Pointer to the UI widget */
	UPROPERTY(Transient)
	TObjectPtr<UShooterUI> ShooterUI;

	/** Map of scores by team ID */
	TMap<uint8, int32> TeamScores;

	/** NPC class spawned as a stationary training target */
	UPROPERTY(EditDefaultsOnly, Category="Shooter|Training Target")
	TSubclassOf<AShooterNPC> TrainingTargetNPCClass;

	/** If true, spawn a passive NPC target when the shooter map starts */
	UPROPERTY(EditDefaultsOnly, Category="Shooter|Training Target")
	bool bSpawnTrainingTarget = false;

	/** Health assigned to the spawned target NPC */
	UPROPERTY(EditDefaultsOnly, Category="Shooter|Training Target", meta = (ClampMin = 1))
	float TrainingTargetHealth = 100.0f;

	/** Distance in front of the first player where the target NPC spawns */
	UPROPERTY(EditDefaultsOnly, Category="Shooter|Training Target", meta = (ClampMin = 100, Units = "cm"))
	float TrainingTargetDistance = 1400.0f;

	/** Team assigned to the spawned target NPC */
	UPROPERTY(EditDefaultsOnly, Category="Shooter|Training Target")
	uint8 TrainingTargetTeam = 1;

	/** Runtime pointer to the spawned training target */
	UPROPERTY(Transient)
	TObjectPtr<AShooterNPC> SpawnedTrainingTarget;

protected:

	/** Determines how many local players should be spawned on game start */
	UPROPERTY(EditDefaultsOnly, Category="Local Multiplayer", meta = (ClampMin = 1, ClampMax = 4))
	int32 NumberOfLocalPlayers = 1;

	/** Used to assign players to different PlayerStarts in the level */
	int32 CurrentPlayerStartAssignment = 0;

protected:

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Assigns a PlayerStart to a specific player */
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

public:

	/** Constructor */
	AShooterGameMode();

	/** Increases the score for the given team */
	void IncrementTeamScore(uint8 TeamByte);

	/** Returns true if enemy NPCs should be used */
	bool ShouldSpawnEnemyNPCs() const;

protected:

	/** Spawns the passive training target in front of the first local player */
	void SpawnTrainingTarget();
};
