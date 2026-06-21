// Copyright Epic Games, Inc. All Rights Reserved.


#include "Variant_Shooter/ShooterPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"
#include "ShooterCharacter.h"
#include "ShooterGameMode.h"
#include "ShooterGameOverMenu.h"
#include "ShooterHitMarker.h"
#include "ShooterUI.h"
#include "ShooterWeapon.h"
#include "ShooterBulletCounterUI.h"
#include "FPS_DEMO.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Input/SVirtualJoystick.h"
#include "Engine/Engine.h"
#include "TimerManager.h"
#include "Widgets/SOverlay.h"

void AShooterPlayerController::PostInitProperties()
{
	Super::PostInitProperties();

	GrenadeLauncherScoreCost = 50;
}

void AShooterPlayerController::BeginPlay()
{
	Super::BeginPlay();

	GrenadeLauncherScoreCost = 50;

	if (IsLocalPlayerController())
	{
		EnsureShooterUI();
	}
}

void AShooterPlayerController::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	HideHitMarker();
	GetWorldTimerManager().ClearTimer(HitMarkerTimer);

	if (GEngine && GEngine->GameViewport && GameOverMenuWidget.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(GameOverMenuWidget.ToSharedRef());
	}
	GameOverMenuWidget.Reset();
	GameOverMenuContent.Reset();

	Super::EndPlay(EndPlayReason);
}

void AShooterPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// add the input mapping contexts
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

			// only add these IMCs if we're not using mobile touch input
			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}
		}

		if (ShouldUseTouchControls())
		{
			// spawn the mobile controls widget
			MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

			if (MobileControlsWidget)
			{
				// add the controls to the player screen
				MobileControlsWidget->AddToPlayerScreen(0);

			} else {

				UE_LOG(LogFPS_DEMO, Error, TEXT("Could not spawn mobile controls widget."));

			}
		}

		// create the bullet counter widget and add it to the screen
		BulletCounterUI = CreateWidget<UShooterBulletCounterUI>(this, BulletCounterUIClass);

		if (BulletCounterUI)
		{
			BulletCounterUI->AddToPlayerScreen(0);

		} else {

			UE_LOG(LogFPS_DEMO, Error, TEXT("Could not spawn bullet counter widget."));

		}
	}
}

void AShooterPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// subscribe to the pawn's OnDestroyed delegate
	InPawn->OnDestroyed.AddDynamic(this, &AShooterPlayerController::OnPawnDestroyed);

	// is this a shooter character?
	if (AShooterCharacter* ShooterCharacter = Cast<AShooterCharacter>(InPawn))
	{
		// add the player tag
		ShooterCharacter->Tags.Add(PlayerPawnTag);

		// set the team
		ShooterCharacter->SetTeam(TeamByte);
		ShooterCharacter->SetImmuneToBulletDamage(false);
		ShooterCharacter->SetMaxHP(PlayerMaxHP, true);

		BindShooterCharacterHUD(ShooterCharacter);

		// force update the life bar
		ShooterCharacter->OnDamaged.Broadcast(1.0f);
	}
}

void AShooterPlayerController::AcknowledgePossession(APawn* InPawn)
{
	Super::AcknowledgePossession(InPawn);

	if (AShooterCharacter* ShooterCharacter = Cast<AShooterCharacter>(InPawn))
	{
		BindShooterCharacterHUD(ShooterCharacter);
	}
}

void AShooterPlayerController::OnPawnDestroyed(AActor* DestroyedActor)
{
	// reset the bullet counter HUD
	if (IsValid(BulletCounterUI))
	{
		BulletCounterUI->BP_UpdateBulletCounter(0, 0);
	}

	if (!HasAuthority())
	{
		return;
	}

	if (TeamByte < TeamTags.Num())
	{
		// find the player start
		TArray<AActor*> ActorList;
		UGameplayStatics::GetAllActorsOfClassWithTag(GetWorld(), APlayerStart::StaticClass(), TeamTags[TeamByte], ActorList);

		if (ActorList.Num() > 0)
		{
			// select a random player start
			AActor* RandomPlayerStart = ActorList[FMath::RandRange(0, ActorList.Num() - 1)];

			// spawn a character at the player start
			const FTransform SpawnTransform = RandomPlayerStart->GetActorTransform();

			if (AShooterCharacter* RespawnedCharacter = GetWorld()->SpawnActor<AShooterCharacter>(CharacterClass, SpawnTransform))
			{
				// possess the character
				Possess(RespawnedCharacter);
			}
		}
	}
}

void AShooterPlayerController::OnBulletCountUpdated(int32 MagazineSize, int32 Bullets)
{
	// update the UI
	if (BulletCounterUI)
	{
		BulletCounterUI->BP_UpdateBulletCounter(MagazineSize, Bullets);
	}

	if (!IsLocalController())
	{
		ClientUpdateBulletCounter(MagazineSize, Bullets);
	}
}

void AShooterPlayerController::OnPawnDamaged(float LifePercent)
{
	if (IsValid(BulletCounterUI))
	{
		BulletCounterUI->BP_Damaged(LifePercent);
	}

	if (!IsLocalController())
	{
		ClientNotifyPawnDamaged(LifePercent);
	}
}

void AShooterPlayerController::HideHitMarker()
{
	if (GEngine && GEngine->GameViewport && HitMarkerWidget.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(HitMarkerWidget.ToSharedRef());
	}

	HitMarkerWidget.Reset();
	HitMarkerContent.Reset();
}

void AShooterPlayerController::ShowLocalGameOverMenu(const FText& WinnerText)
{
	if (!IsLocalPlayerController() || !GEngine || !GEngine->GameViewport || GameOverMenuWidget.IsValid())
	{
		return;
	}

	SetShowMouseCursor(true);
	SetIgnoreMoveInput(true);
	SetIgnoreLookInput(true);

	FInputModeUIOnly InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);

	GameOverMenuContent =
		SNew(SShooterGameOverMenu)
		.WinnerText(WinnerText)
		.OnReturnToMenuSelected(FOnShooterReturnToMenuSelected::CreateUObject(this, &AShooterPlayerController::HandleReturnToMenuSelected));

	GameOverMenuWidget = GameOverMenuContent;
	GEngine->GameViewport->AddViewportWidgetContent(GameOverMenuWidget.ToSharedRef(), 110);
	FSlateApplication::Get().SetKeyboardFocus(GameOverMenuContent, EFocusCause::SetDirectly);
}

void AShooterPlayerController::HandleReturnToMenuSelected()
{
	if (GEngine && GEngine->GameViewport && GameOverMenuWidget.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(GameOverMenuWidget.ToSharedRef());
	}
	GameOverMenuWidget.Reset();
	GameOverMenuContent.Reset();

	ClientTravel(TEXT("/Game/Variant_Shooter/Lvl_Shooter"), TRAVEL_Absolute);
}

void AShooterPlayerController::BindShooterCharacterHUD(AShooterCharacter* ShooterCharacter)
{
	if (!ShooterCharacter)
	{
		return;
	}

	ShooterCharacter->OnBulletCountUpdated.RemoveDynamic(this, &AShooterPlayerController::OnBulletCountUpdated);
	ShooterCharacter->OnDamaged.RemoveDynamic(this, &AShooterPlayerController::OnPawnDamaged);
	ShooterCharacter->OnBulletCountUpdated.AddDynamic(this, &AShooterPlayerController::OnBulletCountUpdated);
	ShooterCharacter->OnDamaged.AddDynamic(this, &AShooterPlayerController::OnPawnDamaged);
}

void AShooterPlayerController::EnsureShooterUI()
{
	if (ShooterUI || !IsLocalPlayerController() || GetNetMode() != NM_Client)
	{
		return;
	}

	TSubclassOf<UShooterUI> WidgetClass = ShooterUIClass;
	if (!WidgetClass)
	{
		WidgetClass = LoadClass<UShooterUI>(nullptr, TEXT("/Game/Variant_Shooter/UI/UI_Shooter.UI_Shooter_C"));
	}

	if (!WidgetClass)
	{
		return;
	}

	ShooterUI = CreateWidget<UShooterUI>(this, WidgetClass);
	if (ShooterUI)
	{
		ShooterUI->AddToPlayerScreen(0);
	}
}

void AShooterPlayerController::TryGrantGrenadeLauncherReward()
{
	if (GrenadeLauncherScoreCost <= 0 || RewardScore < GrenadeLauncherScoreCost)
	{
		return;
	}

	TSubclassOf<AShooterWeapon> WeaponToGrant = GrenadeLauncherWeaponClass;
	if (!WeaponToGrant)
	{
		WeaponToGrant = LoadClass<AShooterWeapon>(nullptr, TEXT("/Game/Variant_Shooter/Blueprints/Pickups/Weapons/BP_ShooterWeapon_GrenadeLauncher.BP_ShooterWeapon_GrenadeLauncher_C"));
	}

	while (RewardScore >= GrenadeLauncherScoreCost)
	{
		RewardScore -= GrenadeLauncherScoreCost;

		if (AShooterCharacter* ShooterCharacter = Cast<AShooterCharacter>(GetPawn()))
		{
			if (WeaponToGrant)
			{
				ShooterCharacter->AddWeaponClass(WeaponToGrant);
			}
		}
	}
}

bool AShooterPlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}

void AShooterPlayerController::SetTeam(uint8 Team)
{
	TeamByte = Team;

	// if we already have a pawn, set its team
	if (AShooterCharacter* ShooterCharacter = Cast<AShooterCharacter>(GetPawn()))
	{
		ShooterCharacter->SetTeam(Team);
	}
}

void AShooterPlayerController::AddNPCKillScore()
{
	RewardScore += NPCKillScore;

	if (AShooterGameMode* ShooterGameMode = Cast<AShooterGameMode>(GetWorld()->GetAuthGameMode()))
	{
		ShooterGameMode->AddTeamScore(TeamByte, NPCKillScore);
	}

	TryGrantGrenadeLauncherReward();
}

void AShooterPlayerController::AddPlayerKillScore()
{
	RewardScore += PlayerKillScore;

	if (AShooterGameMode* ShooterGameMode = Cast<AShooterGameMode>(GetWorld()->GetAuthGameMode()))
	{
		ShooterGameMode->AddTeamScore(TeamByte, PlayerKillScore);
	}

	TryGrantGrenadeLauncherReward();
}

void AShooterPlayerController::ClientShowGoalWinner_Implementation(uint8 WinningTeam, const FText& WinnerText)
{
	EnsureShooterUI();
	if (ShooterUI)
	{
		ShooterUI->BP_ShowGoalWinner(WinningTeam, WinnerText);
	}

	if (GetNetMode() == NM_Client)
	{
		ShowLocalGameOverMenu(WinnerText);
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			8.0f,
			FColor::Green,
			WinnerText.ToString());
	}
}

void AShooterPlayerController::ClientUpdateBulletCounter_Implementation(int32 MagazineSize, int32 Bullets)
{
	if (BulletCounterUI)
	{
		BulletCounterUI->BP_UpdateBulletCounter(MagazineSize, Bullets);
	}
}

void AShooterPlayerController::ClientNotifyPawnDamaged_Implementation(float LifePercent)
{
	if (IsValid(BulletCounterUI))
	{
		BulletCounterUI->BP_Damaged(LifePercent);
	}
}

void AShooterPlayerController::ClientUpdateTeamScore_Implementation(uint8 UpdatedTeamByte, int32 Score)
{
	EnsureShooterUI();
	if (ShooterUI)
	{
		ShooterUI->BP_UpdateScore(UpdatedTeamByte, Score);
	}
}

void AShooterPlayerController::ClientShowHitMarker_Implementation()
{
	if (!IsLocalPlayerController() || !GEngine || !GEngine->GameViewport)
	{
		return;
	}

	if (!HitMarkerWidget.IsValid())
	{
		HitMarkerContent = SNew(SShooterHitMarker);
		HitMarkerWidget =
			SNew(SOverlay)
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				HitMarkerContent.ToSharedRef()
			];

		GEngine->GameViewport->AddViewportWidgetContent(HitMarkerWidget.ToSharedRef(), 90);
	}

	GetWorldTimerManager().ClearTimer(HitMarkerTimer);
	GetWorldTimerManager().SetTimer(
		HitMarkerTimer,
		this,
		&AShooterPlayerController::HideHitMarker,
		HitMarkerDuration,
		false);
}
