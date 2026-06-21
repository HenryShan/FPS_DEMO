// Copyright Epic Games, Inc. All Rights Reserved.

#include "ShooterGameInstance.h"

void UShooterGameInstance::SetPendingStartup(EShooterPendingStartup InPendingStartup)
{
	PendingStartup = InPendingStartup;
}

EShooterPendingStartup UShooterGameInstance::ConsumePendingStartup()
{
	const EShooterPendingStartup Result = PendingStartup;
	PendingStartup = EShooterPendingStartup::ShowMenu;
	return Result;
}
