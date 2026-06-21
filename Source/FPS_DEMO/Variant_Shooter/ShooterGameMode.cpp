// Copyright Epic Games, Inc. All Rights Reserved.


#include "Variant_Shooter/ShooterGameMode.h"
#include "FPS_DEMO.h"
#include "ShooterGameOverMenu.h"
#include "ShooterGameInstance.h"
#include "ShooterModeMenu.h"
#include "ShooterUI.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "ShooterPlayerController.h"
#include "ShooterNPC.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/Engine.h"
#include "ShooterCharacter.h"
#include "TimerManager.h"
#include "AI/ShooterNPCSpawner.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SWidget.h"
#include "Widgets/SOverlay.h"
#include "Styling/AppStyle.h"

namespace
{
	constexpr int32 ShooterDirectIPPort = 7777;
	constexpr int32 ShooterRequiredOnlinePlayers = 2;
	const TCHAR* ShooterOnlineHostOption = TEXT("ShooterOnlineHost");
}

AShooterGameMode::AShooterGameMode()
{
}

void AShooterGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	bool bStartAsOnlineHost = false;
	if (UShooterGameInstance* ShooterGameInstance = GetGameInstance<UShooterGameInstance>())
	{
		bStartAsOnlineHost = ShooterGameInstance->ConsumePendingStartup() == EShooterPendingStartup::OnlineHost;
	}
	bStartAsOnlineHost |= UGameplayStatics::HasOption(Options, ShooterOnlineHostOption);

	if (bStartAsOnlineHost || GetNetMode() == NM_DedicatedServer)
	{
		bDirectIPOnlineHost = true;
		bWaitingForOnlineAttendee = true;
		bStartPlayersAsSpectators = true;
	}
}

void AShooterGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (bDirectIPOnlineHost)
	{
		if (GetNetMode() != NM_DedicatedServer)
		{
			GetGameInstance()->EnableListenServer(true, ShooterDirectIPPort);
			ShowOnlineWaitingMessage();
		}
		TryStartOnlineGameIfReady();
		return;
	}

	ShowStartupMenu();
}

void AShooterGameMode::PostLogin(APlayerController* NewPlayer)
{
	if (bDirectIPOnlineHost)
	{
		AssignOnlineTeam(NewPlayer);
	}

	Super::PostLogin(NewPlayer);

	TryStartOnlineGameIfReady();
}

void AShooterGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	if (bWaitingForOnlineAttendee)
	{
		if (NewPlayer)
		{
			NewPlayer->SetIgnoreMoveInput(true);
			NewPlayer->SetIgnoreLookInput(true);
			NewPlayer->SetShowMouseCursor(true);
		}
		return;
	}

	Super::HandleStartingNewPlayer_Implementation(NewPlayer);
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

void AShooterGameMode::ShowStartupMenu()
{
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PlayerController || !GEngine || !GEngine->GameViewport)
	{
		UE_LOG(LogFPS_DEMO, Warning, TEXT("Shooter startup menu skipped because the player controller or viewport is unavailable."));
		StartShooterGame(EShooterGameStartupMode::SinglePlay);
		return;
	}

	SetPause(PlayerController);

	PlayerController->SetShowMouseCursor(true);
	PlayerController->SetIgnoreMoveInput(true);
	PlayerController->SetIgnoreLookInput(true);

	FInputModeUIOnly InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PlayerController->SetInputMode(InputMode);

	StartupMenuContent =
		SNew(SShooterModeMenu)
		.OnModeSelected(FOnShooterModeSelected::CreateUObject(this, &AShooterGameMode::HandleStartupModeSelected))
		.OnOnlineHostSelected(FOnShooterOnlineHostSelected::CreateUObject(this, &AShooterGameMode::HandleOnlineHostSelected))
		.OnOnlineJoinSelected(FOnShooterOnlineJoinSelected::CreateUObject(this, &AShooterGameMode::HandleOnlineJoinSelected))
		.OnQuitSelected(FOnShooterQuitSelected::CreateUObject(this, &AShooterGameMode::HandleStartupQuitSelected));

	StartupMenuWidget = StartupMenuContent;
	GEngine->GameViewport->AddViewportWidgetContent(StartupMenuWidget.ToSharedRef(), 100);

	FSlateApplication::Get().SetKeyboardFocus(StartupMenuContent, EFocusCause::SetDirectly);

	UE_LOG(LogFPS_DEMO, Log, TEXT("Shooter startup menu displayed."));
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Cyan, TEXT("Shooter startup menu displayed."));
	}
}

void AShooterGameMode::HandleStartupModeSelected(EShooterGameStartupMode SelectedMode)
{
	DismissStartupMenu();
	StartShooterGame(SelectedMode);
}

void AShooterGameMode::HandleOnlineHostSelected()
{
	if (UShooterGameInstance* ShooterGameInstance = GetGameInstance<UShooterGameInstance>())
	{
		ShooterGameInstance->SetPendingStartup(EShooterPendingStartup::OnlineHost);
	}

	DismissStartupMenu();

	const FName CurrentLevelName = FName(*UGameplayStatics::GetCurrentLevelName(GetWorld(), true));
	UGameplayStatics::OpenLevel(
		GetWorld(),
		CurrentLevelName,
		true,
		FString::Printf(TEXT("listen?%s=1?Port=%d"), ShooterOnlineHostOption, ShooterDirectIPPort));
}

void AShooterGameMode::ShowOnlineWaitingMessage()
{
	if (OnlineWaitingWidget.IsValid() || !GEngine || !GEngine->GameViewport)
	{
		return;
	}

	if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		PlayerController->SetShowMouseCursor(true);
		PlayerController->SetIgnoreMoveInput(true);
		PlayerController->SetIgnoreLookInput(true);

		FInputModeUIOnly InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PlayerController->SetInputMode(InputMode);
	}

	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 34);
	const FSlateFontInfo BodyFont = FCoreStyle::GetDefaultFontStyle("Regular", 17);
	const FSlateColor TextColor(FLinearColor(0.92f, 0.94f, 0.96f, 1.0f));

	OnlineWaitingWidget =
		SNew(SOverlay)

		+ SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			SNew(SBackgroundBlur)
			.BlurStrength(14.0f)
			.BlurRadius(8)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(0.02f, 0.025f, 0.03f, 0.62f))
				.Padding(0.0f)
			]
		]

		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			.BorderBackgroundColor(FLinearColor(0.05f, 0.06f, 0.07f, 0.95f))
			.Padding(FMargin(44.0f, 34.0f))
			[
				SNew(SBox)
				.WidthOverride(560.0f)
				[
					SNew(SVerticalBox)

					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					.Padding(0.0f, 0.0f, 0.0f, 16.0f)
					[
						SNew(STextBlock)
						.Font(TitleFont)
						.ColorAndOpacity(TextColor)
						.Justification(ETextJustify::Center)
						.Text(NSLOCTEXT("Shooter", "ShooterWaitingForPlayerTitle", "Waiting for Player 2"))
					]

					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					[
						SNew(STextBlock)
						.Font(BodyFont)
						.ColorAndOpacity(TextColor)
						.Justification(ETextJustify::Center)
						.AutoWrapText(true)
						.Text(FText::Format(
							NSLOCTEXT("Shooter", "ShooterWaitingForPlayerBody", "Host is listening on port {0}. The match will start when another player joins."),
							FText::AsNumber(ShooterDirectIPPort)))
					]
				]
			]
		];

	GEngine->GameViewport->AddViewportWidgetContent(OnlineWaitingWidget.ToSharedRef(), 100);
}

void AShooterGameMode::DismissOnlineWaitingMessage()
{
	if (GEngine && GEngine->GameViewport && OnlineWaitingWidget.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(OnlineWaitingWidget.ToSharedRef());
	}
	OnlineWaitingWidget.Reset();
}

void AShooterGameMode::TryStartOnlineGameIfReady()
{
	if (!bDirectIPOnlineHost || !bWaitingForOnlineAttendee || bShooterGameStarted || !GetWorld())
	{
		return;
	}

	int32 OnlinePlayerCount = 0;
	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		if (Iterator->Get())
		{
			++OnlinePlayerCount;
		}
	}

	if (OnlinePlayerCount < ShooterRequiredOnlinePlayers)
	{
		return;
	}

	bWaitingForOnlineAttendee = false;
	bStartPlayersAsSpectators = false;
	DismissOnlineWaitingMessage();

	CurrentPlayerStartAssignment = 0;
	StartShooterGame(EShooterGameStartupMode::OnlinePlay);

	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		APlayerController* PlayerController = Iterator->Get();
		if (!PlayerController)
		{
			continue;
		}

		PlayerController->SetIgnoreMoveInput(false);
		PlayerController->SetIgnoreLookInput(false);
		PlayerController->SetShowMouseCursor(false);

		if (PlayerController->IsLocalPlayerController())
		{
			PlayerController->SetInputMode(FInputModeGameOnly());
		}

		if (!PlayerController->GetPawn())
		{
			RestartPlayer(PlayerController);
		}
	}

	UE_LOG(LogFPS_DEMO, Log, TEXT("Direct-IP online game started with %d players."), OnlinePlayerCount);
}

void AShooterGameMode::HandleOnlineJoinSelected(const FString& JoinAddress)
{
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PlayerController)
	{
		return;
	}

	FString SanitizedAddress = JoinAddress.TrimStartAndEnd();
	if (SanitizedAddress.IsEmpty())
	{
		SanitizedAddress = TEXT("127.0.0.1:7777");
	}

	if (!SanitizedAddress.Contains(TEXT(":")))
	{
		SanitizedAddress += FString::Printf(TEXT(":%d"), ShooterDirectIPPort);
	}

	DismissStartupMenu();

	UE_LOG(LogFPS_DEMO, Log, TEXT("Joining direct-IP shooter host at %s."), *SanitizedAddress);
	PlayerController->ClientTravel(SanitizedAddress, TRAVEL_Absolute);
}

void AShooterGameMode::HandleStartupQuitSelected()
{
	if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		UKismetSystemLibrary::QuitGame(GetWorld(), PlayerController, EQuitPreference::Quit, false);
	}
}

void AShooterGameMode::DismissStartupMenu()
{
	if (GEngine && GEngine->GameViewport && StartupMenuWidget.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(StartupMenuWidget.ToSharedRef());
		StartupMenuWidget.Reset();
		StartupMenuContent.Reset();
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (PlayerController)
	{
		ClearPause();
		PlayerController->SetShowMouseCursor(false);
		PlayerController->SetIgnoreMoveInput(false);
		PlayerController->SetIgnoreLookInput(false);
		PlayerController->SetInputMode(FInputModeGameOnly());
	}
}

void AShooterGameMode::ShowGameOverMenu(const FText& WinnerText)
{
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PlayerController || !GEngine || !GEngine->GameViewport)
	{
		return;
	}

	PlayerController->SetShowMouseCursor(true);
	PlayerController->SetIgnoreMoveInput(true);
	PlayerController->SetIgnoreLookInput(true);

	FInputModeUIOnly InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PlayerController->SetInputMode(InputMode);

	GameOverMenuContent =
		SNew(SShooterGameOverMenu)
		.WinnerText(WinnerText)
		.OnReturnToMenuSelected(FOnShooterReturnToMenuSelected::CreateUObject(this, &AShooterGameMode::HandleReturnToMenuSelected));

	GameOverMenuWidget = GameOverMenuContent;
	GEngine->GameViewport->AddViewportWidgetContent(GameOverMenuWidget.ToSharedRef(), 110);

	FSlateApplication::Get().SetKeyboardFocus(GameOverMenuContent, EFocusCause::SetDirectly);
}

void AShooterGameMode::HandleReturnToMenuSelected()
{
	if (GEngine && GEngine->GameViewport && GameOverMenuWidget.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(GameOverMenuWidget.ToSharedRef());
		GameOverMenuWidget.Reset();
		GameOverMenuContent.Reset();
	}

	const FName CurrentLevelName = FName(*UGameplayStatics::GetCurrentLevelName(GetWorld(), true));
	UGameplayStatics::OpenLevel(GetWorld(), CurrentLevelName);
}

void AShooterGameMode::StartShooterGame(EShooterGameStartupMode SelectedMode)
{
	if (bShooterGameStarted)
	{
		return;
	}

	bShooterGameStarted = true;
	bSpawnTrainingTarget = SelectedMode == EShooterGameStartupMode::ShootingRange;
	NumberOfLocalPlayers = 1;

	if (SelectedMode == EShooterGameStartupMode::OnlinePlay)
	{
		bDirectIPOnlineHost = true;
		NextOnlineTeamAssignment = 0;

		for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
		{
			AssignOnlineTeam(Iterator->Get());
		}
	}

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
	StartNPCSpawners();
	RegisterGoalActors();

	if (RegisteredGoalActors.IsEmpty())
	{
		GetWorldTimerManager().SetTimer(
			GoalRegistrationRetryTimer,
			this,
			&AShooterGameMode::RegisterGoalActors,
			0.5f,
			true);
	}
}

void AShooterGameMode::AssignOnlineTeam(APlayerController* PlayerController)
{
	if (AShooterPlayerController* ShooterPlayerController = Cast<AShooterPlayerController>(PlayerController))
	{
		ShooterPlayerController->SetTeam(static_cast<uint8>(NextOnlineTeamAssignment % 2));
		++NextOnlineTeamAssignment;
	}
}

void AShooterGameMode::StartNPCSpawners()
{
	TArray<AActor*> NPCSpawners;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AShooterNPCSpawner::StaticClass(), NPCSpawners);

	for (AActor* NPCSpawnerActor : NPCSpawners)
	{
		if (AShooterNPCSpawner* NPCSpawner = Cast<AShooterNPCSpawner>(NPCSpawnerActor))
		{
			NPCSpawner->StartSpawning();
		}
	}
}

void AShooterGameMode::IncrementTeamScore(uint8 TeamByte)
{
	AddTeamScore(TeamByte, 1);
}

void AShooterGameMode::AddTeamScore(uint8 TeamByte, int32 ScoreDelta)
{
	// retrieve the team score if any
	int32 Score = 0;
	if (int32* FoundScore = TeamScores.Find(TeamByte))
	{
		Score = *FoundScore;
	}

	// increment the score for the given team
	Score += ScoreDelta;
	TeamScores.Add(TeamByte, Score);

	// update the UI
	if (ShooterUI)
	{
		ShooterUI->BP_UpdateScore(TeamByte, Score);
	}

	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		if (AShooterPlayerController* ShooterPlayerController = Cast<AShooterPlayerController>(Iterator->Get()))
		{
			ShooterPlayerController->ClientUpdateTeamScore(TeamByte, Score);
		}
	}
}

bool AShooterGameMode::ShouldSpawnEnemyNPCs() const
{
	// Level-placed NPC spawners are disabled while the single passive training target is active.
	return bShooterGameStarted && NumberOfLocalPlayers < 2 && !bSpawnTrainingTarget;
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
	SpawnedTrainingTarget->OnPawnDeath.AddDynamic(this, &AShooterGameMode::OnTrainingTargetDied);
}

void AShooterGameMode::OnTrainingTargetDied()
{
	SpawnedTrainingTarget = nullptr;

	if (bSpawnTrainingTarget && TrainingTargetRespawnDelay >= 0.0f)
	{
		GetWorldTimerManager().SetTimer(
			TrainingTargetRespawnTimer,
			this,
			&AShooterGameMode::SpawnTrainingTarget,
			TrainingTargetRespawnDelay,
			false);
	}
}

void AShooterGameMode::RegisterGoalActors()
{
	TArray<AActor*> GoalActors;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), GoalActorTag, GoalActors);

	UE_LOG(
		LogFPS_DEMO,
		Log,
		TEXT("Shooter goal scan found %d actor(s) with tag '%s'."),
		GoalActors.Num(),
		*GoalActorTag.ToString());

	for (AActor* GoalActor : GoalActors)
	{
		RegisterGoalActor(GoalActor);
	}

	if (!RegisteredGoalActors.IsEmpty())
	{
		GetWorldTimerManager().ClearTimer(GoalRegistrationRetryTimer);
	}
}

void AShooterGameMode::RegisterGoalActor(AActor* GoalActor)
{
	if (!IsValid(GoalActor))
	{
		return;
	}

	if (RegisteredGoalActors.Contains(GoalActor))
	{
		return;
	}

	RegisteredGoalActors.Add(GoalActor);

	FVector BoundsOrigin = FVector::ZeroVector;
	FVector BoundsExtent = FVector::ZeroVector;
	GoalActor->GetActorBounds(false, BoundsOrigin, BoundsExtent);

	UBoxComponent* GoalTrigger = NewObject<UBoxComponent>(GoalActor, TEXT("ShooterGoalTrigger"));
	if (GoalTrigger)
	{
		GoalTrigger->SetBoxExtent(BoundsExtent + FVector(10.0f), false);
		GoalTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		GoalTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
		GoalTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
		GoalTrigger->SetGenerateOverlapEvents(true);
		GoalTrigger->OnComponentBeginOverlap.AddDynamic(this, &AShooterGameMode::OnGoalComponentBeginOverlap);
		GoalTrigger->RegisterComponent();
		GoalTrigger->SetWorldLocation(BoundsOrigin);
		if (USceneComponent* RootSceneComponent = GoalActor->GetRootComponent())
		{
			GoalTrigger->AttachToComponent(RootSceneComponent, FAttachmentTransformRules::KeepWorldTransform);
		}

		GoalTriggers.Add(GoalTrigger);
		CheckGoalTriggerForExistingOverlaps(GoalTrigger);
	}

	TArray<UPrimitiveComponent*> PrimitiveComponents;
	GoalActor->GetComponents<UPrimitiveComponent>(PrimitiveComponents);

	for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
	{
		if (!PrimitiveComponent)
		{
			continue;
		}

		PrimitiveComponent->SetGenerateOverlapEvents(true);
		PrimitiveComponent->OnComponentBeginOverlap.RemoveDynamic(this, &AShooterGameMode::OnGoalComponentBeginOverlap);
		PrimitiveComponent->OnComponentHit.RemoveDynamic(this, &AShooterGameMode::OnGoalComponentHit);
		PrimitiveComponent->OnComponentBeginOverlap.AddDynamic(this, &AShooterGameMode::OnGoalComponentBeginOverlap);
		PrimitiveComponent->OnComponentHit.AddDynamic(this, &AShooterGameMode::OnGoalComponentHit);
	}

	UE_LOG(
		LogFPS_DEMO,
		Log,
		TEXT("Registered shooter goal actor '%s' at %s with bounds extent %s."),
		*GoalActor->GetName(),
		*BoundsOrigin.ToCompactString(),
		*BoundsExtent.ToCompactString());

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			5.0f,
			FColor::Cyan,
			FString::Printf(TEXT("Registered shooter goal: %s"), *GoalActor->GetName()));
	}
}

void AShooterGameMode::CheckGoalTriggerForExistingOverlaps(UPrimitiveComponent* GoalComponent)
{
	if (!GoalComponent || bGoalHasWinner)
	{
		return;
	}

	TArray<AActor*> OverlappingActors;
	GoalComponent->GetOverlappingActors(OverlappingActors, AShooterCharacter::StaticClass());

	for (AActor* OverlappingActor : OverlappingActors)
	{
		AShooterCharacter* WinningCharacter = Cast<AShooterCharacter>(OverlappingActor);
		if (WinningCharacter && !WinningCharacter->IsDead())
		{
			HandleGoalReached(WinningCharacter);
			return;
		}
	}
}

void AShooterGameMode::OnGoalComponentBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (bGoalHasWinner)
	{
		return;
	}

	AShooterCharacter* WinningCharacter = Cast<AShooterCharacter>(OtherActor);
	if (!WinningCharacter || WinningCharacter->IsDead())
	{
		return;
	}

	UE_LOG(LogFPS_DEMO, Log, TEXT("Shooter goal overlap reached by '%s'."), *WinningCharacter->GetName());
	HandleGoalReached(WinningCharacter);
}

void AShooterGameMode::OnGoalComponentHit(
	UPrimitiveComponent* HitComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	FVector NormalImpulse,
	const FHitResult& Hit)
{
	if (bGoalHasWinner)
	{
		return;
	}

	AShooterCharacter* WinningCharacter = Cast<AShooterCharacter>(OtherActor);
	if (!WinningCharacter || WinningCharacter->IsDead())
	{
		return;
	}

	UE_LOG(LogFPS_DEMO, Log, TEXT("Shooter goal hit reached by '%s'."), *WinningCharacter->GetName());
	HandleGoalReached(WinningCharacter);
}

void AShooterGameMode::HandleGoalReached(AShooterCharacter* WinningCharacter)
{
	if (bGoalHasWinner || !IsValid(WinningCharacter))
	{
		return;
	}

	bGoalHasWinner = true;
	WinningTeam = WinningCharacter->GetTeam();
	GetWorldTimerManager().ClearTimer(GoalRegistrationRetryTimer);
	GetWorldTimerManager().ClearTimer(TrainingTargetRespawnTimer);

	const FText WinnerText = FText::Format(
		NSLOCTEXT("Shooter", "GoalWinnerFormat", "Player {0} wins!"),
		FText::AsNumber(static_cast<int32>(WinningTeam) + 1));

	if (bStopWinnerOnGoal)
	{
		if (UCharacterMovementComponent* MovementComponent = WinningCharacter->GetCharacterMovement())
		{
			MovementComponent->StopMovementImmediately();
			MovementComponent->DisableMovement();
		}

		if (AController* Controller = WinningCharacter->GetController())
		{
			WinningCharacter->DisableInput(Cast<APlayerController>(Controller));
		}
	}

	if (ShooterUI)
	{
		ShooterUI->BP_ShowGoalWinner(WinningTeam, WinnerText);
	}

	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		if (AShooterPlayerController* ShooterPlayerController = Cast<AShooterPlayerController>(Iterator->Get()))
		{
			ShooterPlayerController->ClientShowGoalWinner(WinningTeam, WinnerText);
		}
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 8.0f, FColor::Green, WinnerText.ToString());
	}

	ShowGameOverMenu(WinnerText);
}
