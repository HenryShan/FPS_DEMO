// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "ShooterGameInstance.generated.h"

UENUM()
enum class EShooterPendingStartup : uint8
{
	ShowMenu,
	OnlineHost
};

/**
 * Small runtime store for startup decisions that need to survive level travel.
 */
UCLASS()
class FPS_DEMO_API UShooterGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	void SetPendingStartup(EShooterPendingStartup InPendingStartup);
	EShooterPendingStartup ConsumePendingStartup();

private:
	EShooterPendingStartup PendingStartup = EShooterPendingStartup::ShowMenu;
};
