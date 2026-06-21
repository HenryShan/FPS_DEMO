// Copyright Epic Games, Inc. All Rights Reserved.

#include "ShooterModeMenu.h"

#include "Styling/AppStyle.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"

void SShooterModeMenu::Construct(const FArguments& InArgs)
{
	OnModeSelected = InArgs._OnModeSelected;
	OnOnlineHostSelected = InArgs._OnOnlineHostSelected;
	OnOnlineJoinSelected = InArgs._OnOnlineJoinSelected;
	OnQuitSelected = InArgs._OnQuitSelected;

	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 42);
	const FSlateFontInfo ButtonFont = FCoreStyle::GetDefaultFontStyle("Bold", 20);
	const FSlateColor TextColor(FLinearColor(0.92f, 0.94f, 0.96f, 1.0f));

	ChildSlot
	[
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
				.BorderBackgroundColor(FLinearColor(0.02f, 0.025f, 0.03f, 0.64f))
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
			.Padding(FMargin(44.0f, 38.0f))
			[
				SNew(SBox)
				.WidthOverride(500.0f)
				[
					SAssignNew(MenuPanel, SVerticalBox)
				]
			]
		]
	];

	ShowMainMenu();
}

void SShooterModeMenu::ShowMainMenu()
{
	if (!MenuPanel.IsValid())
	{
		return;
	}

	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 42);
	const FSlateFontInfo ButtonFont = FCoreStyle::GetDefaultFontStyle("Bold", 20);
	const FSlateColor TextColor(FLinearColor(0.92f, 0.94f, 0.96f, 1.0f));

	MenuPanel->ClearChildren();

	MenuPanel->AddSlot()
	.AutoHeight()
	.HAlign(HAlign_Center)
	.Padding(0.0f, 0.0f, 0.0f, 28.0f)
	[
		SNew(STextBlock)
		.Font(TitleFont)
		.ColorAndOpacity(TextColor)
		.Justification(ETextJustify::Center)
		.Text(NSLOCTEXT("Shooter", "ShooterModeMenuTitle", "FPS Demo"))
	];

	MenuPanel->AddSlot()
	.AutoHeight()
	.Padding(0.0f, 0.0f, 0.0f, 12.0f)
	[
		SNew(SButton)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.ContentPadding(FMargin(20.0f, 14.0f))
		.OnClicked(this, &SShooterModeMenu::HandleSinglePlayClicked)
		[
			SNew(STextBlock)
			.Font(ButtonFont)
			.Text(NSLOCTEXT("Shooter", "ShooterSinglePlay", "Single Play"))
		]
	];

	MenuPanel->AddSlot()
	.AutoHeight()
	.Padding(0.0f, 0.0f, 0.0f, 12.0f)
	[
		SNew(SButton)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.ContentPadding(FMargin(20.0f, 14.0f))
		.OnClicked(this, &SShooterModeMenu::HandleOnlinePlayClicked)
		[
			SNew(STextBlock)
			.Font(ButtonFont)
			.Text(NSLOCTEXT("Shooter", "ShooterOnlinePlay", "Online Play"))
		]
	];

	MenuPanel->AddSlot()
	.AutoHeight()
	.Padding(0.0f, 0.0f, 0.0f, 12.0f)
	[
		SNew(SButton)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.ContentPadding(FMargin(20.0f, 14.0f))
		.OnClicked(this, &SShooterModeMenu::HandleShootingRangeClicked)
		[
			SNew(STextBlock)
			.Font(ButtonFont)
			.Text(NSLOCTEXT("Shooter", "ShooterShootingRange", "Shooting Range"))
		]
	];

	MenuPanel->AddSlot()
	.AutoHeight()
	.Padding(0.0f, 16.0f, 0.0f, 0.0f)
	[
		SNew(SButton)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.ContentPadding(FMargin(20.0f, 12.0f))
		.OnClicked(this, &SShooterModeMenu::HandleQuitClicked)
		[
			SNew(STextBlock)
			.Font(ButtonFont)
			.Text(NSLOCTEXT("Shooter", "ShooterQuit", "Quit"))
		]
	];
}

void SShooterModeMenu::ShowOnlineMenu()
{
	if (!MenuPanel.IsValid())
	{
		return;
	}

	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 34);
	const FSlateFontInfo ButtonFont = FCoreStyle::GetDefaultFontStyle("Bold", 20);
	const FSlateFontInfo LabelFont = FCoreStyle::GetDefaultFontStyle("Regular", 16);
	const FSlateColor TextColor(FLinearColor(0.92f, 0.94f, 0.96f, 1.0f));

	MenuPanel->ClearChildren();

	MenuPanel->AddSlot()
	.AutoHeight()
	.HAlign(HAlign_Center)
	.Padding(0.0f, 0.0f, 0.0f, 24.0f)
	[
		SNew(STextBlock)
		.Font(TitleFont)
		.ColorAndOpacity(TextColor)
		.Justification(ETextJustify::Center)
		.Text(NSLOCTEXT("Shooter", "ShooterOnlineMenuTitle", "Online Play"))
	];

	MenuPanel->AddSlot()
	.AutoHeight()
	.Padding(0.0f, 0.0f, 0.0f, 12.0f)
	[
		SNew(SButton)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.ContentPadding(FMargin(20.0f, 14.0f))
		.OnClicked(this, &SShooterModeMenu::HandleOnlineHostClicked)
		[
			SNew(STextBlock)
			.Font(ButtonFont)
			.Text(NSLOCTEXT("Shooter", "ShooterHostGame", "Host Game"))
		]
	];

	MenuPanel->AddSlot()
	.AutoHeight()
	.Padding(0.0f, 4.0f, 0.0f, 6.0f)
	[
		SNew(STextBlock)
		.Font(LabelFont)
		.ColorAndOpacity(TextColor)
		.Text(NSLOCTEXT("Shooter", "ShooterDirectIPLabel", "Direct IP address"))
	];

	MenuPanel->AddSlot()
	.AutoHeight()
	.Padding(0.0f, 0.0f, 0.0f, 12.0f)
	[
		SAssignNew(JoinAddressTextBox, SEditableTextBox)
		.Text(FText::FromString(TEXT("127.0.0.1:7777")))
		.SelectAllTextWhenFocused(true)
	];

	MenuPanel->AddSlot()
	.AutoHeight()
	.Padding(0.0f, 0.0f, 0.0f, 12.0f)
	[
		SNew(SButton)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.ContentPadding(FMargin(20.0f, 14.0f))
		.OnClicked(this, &SShooterModeMenu::HandleOnlineJoinClicked)
		[
			SNew(STextBlock)
			.Font(ButtonFont)
			.Text(NSLOCTEXT("Shooter", "ShooterJoinDirectIP", "Join Direct IP"))
		]
	];

	MenuPanel->AddSlot()
	.AutoHeight()
	.Padding(0.0f, 16.0f, 0.0f, 0.0f)
	[
		SNew(SButton)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.ContentPadding(FMargin(20.0f, 12.0f))
		.OnClicked(this, &SShooterModeMenu::HandleOnlineBackClicked)
		[
			SNew(STextBlock)
			.Font(ButtonFont)
			.Text(NSLOCTEXT("Shooter", "ShooterOnlineBack", "Back"))
		]
	];
}

FReply SShooterModeMenu::HandleSinglePlayClicked() const
{
	OnModeSelected.ExecuteIfBound(EShooterGameStartupMode::SinglePlay);
	return FReply::Handled();
}

FReply SShooterModeMenu::HandleOnlinePlayClicked()
{
	ShowOnlineMenu();
	return FReply::Handled();
}

FReply SShooterModeMenu::HandleOnlineHostClicked() const
{
	OnOnlineHostSelected.ExecuteIfBound();
	return FReply::Handled();
}

FReply SShooterModeMenu::HandleOnlineJoinClicked() const
{
	FString JoinAddress = TEXT("127.0.0.1:7777");
	if (JoinAddressTextBox.IsValid())
	{
		JoinAddress = JoinAddressTextBox->GetText().ToString().TrimStartAndEnd();
	}

	OnOnlineJoinSelected.ExecuteIfBound(JoinAddress);
	return FReply::Handled();
}

FReply SShooterModeMenu::HandleOnlineBackClicked()
{
	ShowMainMenu();
	return FReply::Handled();
}

FReply SShooterModeMenu::HandleShootingRangeClicked() const
{
	OnModeSelected.ExecuteIfBound(EShooterGameStartupMode::ShootingRange);
	return FReply::Handled();
}

FReply SShooterModeMenu::HandleQuitClicked() const
{
	OnQuitSelected.ExecuteIfBound();
	return FReply::Handled();
}
