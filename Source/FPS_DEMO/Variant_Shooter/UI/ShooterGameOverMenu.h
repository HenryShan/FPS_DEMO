// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

DECLARE_DELEGATE(FOnShooterReturnToMenuSelected);

class FPS_DEMO_API SShooterGameOverMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SShooterGameOverMenu) {}
		SLATE_ARGUMENT(FText, WinnerText)
		SLATE_EVENT(FOnShooterReturnToMenuSelected, OnReturnToMenuSelected)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	FReply HandleReturnToMenuClicked() const;

	FOnShooterReturnToMenuSelected OnReturnToMenuSelected;
};
