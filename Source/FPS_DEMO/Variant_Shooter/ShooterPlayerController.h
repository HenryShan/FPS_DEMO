// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ShooterPlayerController.generated.h"

class UInputMappingContext;
class AShooterCharacter;
class AShooterWeapon;
class UShooterBulletCounterUI;
class UShooterUI;
class SShooterHitMarker;
class SShooterGameOverMenu;

/**
 *  Simple PlayerController for a first person shooter game
 *  Manages input mappings
 *  Respawns the player pawn when it's destroyed
 */
UCLASS(abstract, config="Game")
class FPS_DEMO_API AShooterPlayerController : public APlayerController
{
	GENERATED_BODY()
	
protected:

	/** Input mapping contexts for this player */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	/** Mobile controls widget to spawn */
	UPROPERTY(EditAnywhere, Category="Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** Pointer to the mobile controls widget */
	UPROPERTY()
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** If true, the player will use UMG touch controls even if not playing on mobile platforms */
	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	/** Character class to respawn when the possessed pawn is destroyed */
	UPROPERTY(EditAnywhere, Category="Shooter|Respawn")
	TSubclassOf<AShooterCharacter> CharacterClass;

	/** Type of bullet counter UI widget to spawn */
	UPROPERTY(EditAnywhere, Category="Shooter|UI")
	TSubclassOf<UShooterBulletCounterUI> BulletCounterUIClass;

	/** Type of score/gameplay UI widget to spawn on this client */
	UPROPERTY(EditAnywhere, Category="Shooter|UI")
	TSubclassOf<UShooterUI> ShooterUIClass;

	/** Tag to grant the possessed pawn to flag it as the player */
	UPROPERTY(EditAnywhere, Category="Shooter|Player")
	FName PlayerPawnTag = FName("Player");

	/** Pointer to the bullet counter UI widget */
	UPROPERTY()
	TObjectPtr<UShooterBulletCounterUI> BulletCounterUI;

	/** Pointer to this client's score/gameplay UI widget */
	UPROPERTY()
	TObjectPtr<UShooterUI> ShooterUI;

	/** Team ID for this player */
	uint8 TeamByte = 0;

	/** Tags that identify each team for PlayerStart selection upon respawning */
	UPROPERTY(EditAnywhere, Category="Shooter|Team")
	TArray<FName> TeamTags;

	/** Score earned toward the next grenade launcher reward */
	UPROPERTY(VisibleAnywhere, Category="Shooter|Score")
	int32 RewardScore = 0;

	/** Score needed to receive a grenade launcher */
	UPROPERTY(EditAnywhere, Category="Shooter|Score", meta = (ClampMin = 1))
	int32 GrenadeLauncherScoreCost = 50;

	/** Score awarded to a player when they kill an NPC */
	UPROPERTY(EditAnywhere, Category="Shooter|Score", meta = (ClampMin = 0))
	int32 NPCKillScore = 10;

	/** Score awarded to a player when they kill another human player */
	UPROPERTY(EditAnywhere, Category="Shooter|Score", meta = (ClampMin = 0))
	int32 PlayerKillScore = 25;

	/** Weapon class granted whenever RewardScore reaches GrenadeLauncherScoreCost */
	UPROPERTY(EditAnywhere, Category="Shooter|Reward")
	TSubclassOf<AShooterWeapon> GrenadeLauncherWeaponClass;

	/** Max HP assigned to human player characters whenever they are possessed. */
	UPROPERTY(EditAnywhere, Category="Shooter|Player", meta = (ClampMin = 1))
	float PlayerMaxHP = 500.0f;

	/** Duration to display the center hit marker after damaging a target */
	UPROPERTY(EditAnywhere, Category="Shooter|UI", meta = (ClampMin = 0.01, Units = "s"))
	float HitMarkerDuration = 0.18f;

	/** Full-screen slot widget that owns the hit marker while visible */
	TSharedPtr<SWidget> HitMarkerWidget;

	/** Strong reference to the hit marker content while visible */
	TSharedPtr<SShooterHitMarker> HitMarkerContent;

	/** Timer used to hide the hit marker */
	FTimerHandle HitMarkerTimer;

	/** Full-screen Slate game-over menu shown on this client. */
	TSharedPtr<SWidget> GameOverMenuWidget;

	/** Strong reference to the game-over content while it is on-screen. */
	TSharedPtr<SShooterGameOverMenu> GameOverMenuContent;

protected:

	/** Object initialization */
	virtual void PostInitProperties() override;

	/** Gameplay Initialization */
	virtual void BeginPlay() override;

	/** Gameplay cleanup */
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	/** Initialize input bindings */
	virtual void SetupInputComponent() override;

	/** Pawn initialization */
	virtual void OnPossess(APawn* InPawn) override;

	/** Client-side notification that possession has been acknowledged. */
	virtual void AcknowledgePossession(APawn* InPawn) override;

	/** Called if the possessed pawn is destroyed */
	UFUNCTION()
	void OnPawnDestroyed(AActor* DestroyedActor);

	/** Called when the bullet count on the possessed pawn is updated */
	UFUNCTION()
	void OnBulletCountUpdated(int32 MagazineSize, int32 Bullets);

	/** Called when the possessed pawn is damaged */
	UFUNCTION()
	void OnPawnDamaged(float LifePercent);

	/** Hides the hit marker after its display duration expires. */
	void HideHitMarker();

	/** Shows a local game-over overlay with a return-to-menu action. */
	void ShowLocalGameOverMenu(const FText& WinnerText);

	/** Handles this client pressing the return-to-menu button. */
	void HandleReturnToMenuSelected();

	/** Binds local HUD delegates for a possessed shooter character. */
	void BindShooterCharacterHUD(AShooterCharacter* ShooterCharacter);

	/** Creates this controller's local score/gameplay UI if a class is configured. */
	void EnsureShooterUI();

	/** Grants a grenade launcher if this controller has enough score. */
	void TryGrantGrenadeLauncherReward();

	/** Returns true if the player should use UMG touch controls */
	bool ShouldUseTouchControls() const;

public:

	/** Assigns a team ID to this player */
	void SetTeam(uint8 Team);

	/** Adds reward score for killing an NPC. */
	void AddNPCKillScore();

	/** Adds reward score for killing an opponent player. */
	void AddPlayerKillScore();

	/** Shows this client's hit marker. */
	UFUNCTION(Client, Reliable)
	void ClientShowHitMarker();

	/** Updates this client's bullet counter from the authoritative weapon state. */
	UFUNCTION(Client, Reliable)
	void ClientUpdateBulletCounter(int32 MagazineSize, int32 Bullets);

	/** Updates this client's damage indicator from authoritative HP state. */
	UFUNCTION(Client, Reliable)
	void ClientNotifyPawnDamaged(float LifePercent);

	/** Updates this client's score display. */
	UFUNCTION(Client, Reliable)
	void ClientUpdateTeamScore(uint8 UpdatedTeamByte, int32 Score);

	/** Shows the winning player/team message on this client */
	UFUNCTION(Client, Reliable)
	void ClientShowGoalWinner(uint8 WinningTeam, const FText& WinnerText);
};
