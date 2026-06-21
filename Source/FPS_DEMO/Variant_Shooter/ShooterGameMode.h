// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ShooterGameMode.generated.h"

class AShooterNPC;
class UShooterUI;
class AShooterCharacter;
class UPrimitiveComponent;
class UBoxComponent;
class SShooterModeMenu;
class SShooterGameOverMenu;
enum class EShooterGameStartupMode : uint8;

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

	/** Time to wait before respawning the passive training target after it dies */
	UPROPERTY(EditDefaultsOnly, Category="Shooter|Training Target", meta = (ClampMin = 0, Units = "s"))
	float TrainingTargetRespawnDelay = 10.0f;

	/** Team assigned to the spawned target NPC */
	UPROPERTY(EditDefaultsOnly, Category="Shooter|Training Target")
	uint8 TrainingTargetTeam = 1;

	/** Runtime pointer to the spawned training target */
	UPROPERTY(Transient)
	TObjectPtr<AShooterNPC> SpawnedTrainingTarget;

	/** Timer used to respawn the passive training target after death */
	FTimerHandle TrainingTargetRespawnTimer;

	/** Actors with this tag are treated as winning goal volumes/meshes */
	UPROPERTY(EditDefaultsOnly, Category="Shooter|Goal")
	FName GoalActorTag = FName("ShooterGoal");

	/** If true, entering the goal disables the winning character's movement/input */
	UPROPERTY(EditDefaultsOnly, Category="Shooter|Goal")
	bool bStopWinnerOnGoal = true;

	/** True after a player has reached the goal */
	UPROPERTY(Transient)
	bool bGoalHasWinner = false;

	/** Team/player that reached the goal first */
	UPROPERTY(Transient)
	uint8 WinningTeam = 0;

	/** Goal actors that already have runtime callbacks/triggers. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> RegisteredGoalActors;

	/** Runtime overlap triggers created for goal actors. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBoxComponent>> GoalTriggers;

	/** Timer used to re-scan for World Partition goal actors after BeginPlay. */
	FTimerHandle GoalRegistrationRetryTimer;

	/** Full-screen Slate mode selection menu. */
	TSharedPtr<SWidget> StartupMenuWidget;

	/** Strong reference to the menu content while it is on-screen. */
	TSharedPtr<SShooterModeMenu> StartupMenuContent;

	/** Full-screen Slate game-over menu. */
	TSharedPtr<SWidget> GameOverMenuWidget;

	/** Strong reference to the game-over content while it is on-screen. */
	TSharedPtr<SShooterGameOverMenu> GameOverMenuContent;

	/** True after a mode has been selected and shooter gameplay has started. */
	bool bShooterGameStarted = false;

	/** True while this instance is hosting direct-IP online play. */
	bool bDirectIPOnlineHost = false;

	/** True while a direct-IP host is waiting for the second player before starting gameplay. */
	bool bWaitingForOnlineAttendee = false;

	/** Next team index assigned to a connecting direct-IP player. */
	int32 NextOnlineTeamAssignment = 0;

	/** Full-screen Slate message shown to the host while waiting for player 2. */
	TSharedPtr<SWidget> OnlineWaitingWidget;

protected:

	/** Determines how many local players should be spawned on game start */
	UPROPERTY(EditDefaultsOnly, Category="Local Multiplayer", meta = (ClampMin = 1, ClampMax = 4))
	int32 NumberOfLocalPlayers = 1;

	/** Used to assign players to different PlayerStarts in the level */
	int32 CurrentPlayerStartAssignment = 0;

protected:

	/** Gameplay initialization */
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;

	/** Gameplay begin */
	virtual void BeginPlay() override;

	/** Assigns server-side state after a player connects. */
	virtual void PostLogin(APlayerController* NewPlayer) override;

	/** Starts players unless the online host is waiting for the second player. */
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;

	/** Assigns a PlayerStart to a specific player */
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

public:

	/** Constructor */
	AShooterGameMode();

	/** Increases the score for the given team */
	void IncrementTeamScore(uint8 TeamByte);

	/** Increases the score for the given team by a configurable amount */
	void AddTeamScore(uint8 TeamByte, int32 ScoreDelta);

	/** Returns true if enemy NPCs should be used */
	bool ShouldSpawnEnemyNPCs() const;

protected:

	/** Shows the initial Slate mode menu. */
	void ShowStartupMenu();

	/** Handles a mode selected from the startup menu. */
	void HandleStartupModeSelected(EShooterGameStartupMode SelectedMode);

	/** Starts this machine as the direct-IP listen server. */
	void HandleOnlineHostSelected();

	/** Shows the direct-IP host waiting overlay. */
	void ShowOnlineWaitingMessage();

	/** Removes the direct-IP host waiting overlay. */
	void DismissOnlineWaitingMessage();

	/** Starts online gameplay once the attendee has finished joining. */
	void TryStartOnlineGameIfReady();

	/** Connects this process to a direct-IP listen server. */
	void HandleOnlineJoinSelected(const FString& JoinAddress);

	/** Handles quitting from the startup menu. */
	void HandleStartupQuitSelected();

	/** Removes the startup menu and restores game input. */
	void DismissStartupMenu();

	/** Shows a game-over overlay with a return-to-menu action. */
	void ShowGameOverMenu(const FText& WinnerText);

	/** Reloads the current level so the startup menu is shown again. */
	void HandleReturnToMenuSelected();

	/** Starts the actual shooter game after the menu has selected a mode. */
	void StartShooterGame(EShooterGameStartupMode SelectedMode);

	/** Assigns a two-player online team to this controller. */
	void AssignOnlineTeam(APlayerController* PlayerController);

	/** Starts any level-placed NPC spawners that are enabled for the selected mode. */
	void StartNPCSpawners();

	/** Spawns the passive training target in front of the first local player */
	void SpawnTrainingTarget();

	/** Schedules the passive training target to respawn after it dies */
	UFUNCTION()
	void OnTrainingTargetDied();

	/** Registers goal actors already placed in the current level */
	void RegisterGoalActors();

	/** Adds overlap callbacks to one actor's primitive components */
	void RegisterGoalActor(AActor* GoalActor);

	/** Checks whether any living shooter character is already inside this goal trigger. */
	void CheckGoalTriggerForExistingOverlaps(UPrimitiveComponent* GoalComponent);

	/** Handles a player reaching the goal */
	UFUNCTION()
	void OnGoalComponentBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	/** Handles a player blocking/hitting the goal mesh */
	UFUNCTION()
	void OnGoalComponentHit(
		UPrimitiveComponent* HitComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		FVector NormalImpulse,
		const FHitResult& Hit);

	/** Finalizes the match when a player reaches the goal */
	void HandleGoalReached(AShooterCharacter* WinningCharacter);
};
