// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

enum class EShooterGameStartupMode : uint8
{
	SinglePlay,
	OnlinePlay,
	ShootingRange
};

DECLARE_DELEGATE_OneParam(FOnShooterModeSelected, EShooterGameStartupMode);
DECLARE_DELEGATE(FOnShooterQuitSelected);

class FPS_DEMO_API SShooterModeMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SShooterModeMenu) {}
		SLATE_EVENT(FOnShooterModeSelected, OnModeSelected)
		SLATE_EVENT(FOnShooterQuitSelected, OnQuitSelected)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FReply HandleSinglePlayClicked() const;
	FReply HandleOnlinePlayClicked() const;
	FReply HandleShootingRangeClicked() const;
	FReply HandleQuitClicked() const;

	FOnShooterModeSelected OnModeSelected;
	FOnShooterQuitSelected OnQuitSelected;
};
