// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SEditableTextBox;
class SVerticalBox;

enum class EShooterGameStartupMode : uint8
{
	SinglePlay,
	OnlinePlay,
	ShootingRange
};

DECLARE_DELEGATE_OneParam(FOnShooterModeSelected, EShooterGameStartupMode);
DECLARE_DELEGATE(FOnShooterOnlineHostSelected);
DECLARE_DELEGATE_OneParam(FOnShooterOnlineJoinSelected, const FString&);
DECLARE_DELEGATE(FOnShooterQuitSelected);

class FPS_DEMO_API SShooterModeMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SShooterModeMenu) {}
		SLATE_EVENT(FOnShooterModeSelected, OnModeSelected)
		SLATE_EVENT(FOnShooterOnlineHostSelected, OnOnlineHostSelected)
		SLATE_EVENT(FOnShooterOnlineJoinSelected, OnOnlineJoinSelected)
		SLATE_EVENT(FOnShooterQuitSelected, OnQuitSelected)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	void ShowMainMenu();
	void ShowOnlineMenu();

	FReply HandleSinglePlayClicked() const;
	FReply HandleOnlinePlayClicked();
	FReply HandleOnlineHostClicked() const;
	FReply HandleOnlineJoinClicked() const;
	FReply HandleOnlineBackClicked();
	FReply HandleShootingRangeClicked() const;
	FReply HandleQuitClicked() const;

	FOnShooterModeSelected OnModeSelected;
	FOnShooterOnlineHostSelected OnOnlineHostSelected;
	FOnShooterOnlineJoinSelected OnOnlineJoinSelected;
	FOnShooterQuitSelected OnQuitSelected;

	TSharedPtr<SEditableTextBox> JoinAddressTextBox;
	TSharedPtr<SVerticalBox> MenuPanel;
};
