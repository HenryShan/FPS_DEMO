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

void SShooterModeMenu::Construct(const FArguments& InArgs)
{
	OnModeSelected = InArgs._OnModeSelected;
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
					SNew(SVerticalBox)

					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					.Padding(0.0f, 0.0f, 0.0f, 28.0f)
					[
						SNew(STextBlock)
						.Font(TitleFont)
						.ColorAndOpacity(TextColor)
						.Justification(ETextJustify::Center)
						.Text(NSLOCTEXT("Shooter", "ShooterModeMenuTitle", "FPS Demo"))
					]

					+ SVerticalBox::Slot()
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
					]

					+ SVerticalBox::Slot()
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
					]

					+ SVerticalBox::Slot()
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
					]

					+ SVerticalBox::Slot()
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
					]
				]
			]
		]
	];
}

FReply SShooterModeMenu::HandleSinglePlayClicked() const
{
	OnModeSelected.ExecuteIfBound(EShooterGameStartupMode::SinglePlay);
	return FReply::Handled();
}

FReply SShooterModeMenu::HandleOnlinePlayClicked() const
{
	OnModeSelected.ExecuteIfBound(EShooterGameStartupMode::OnlinePlay);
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
