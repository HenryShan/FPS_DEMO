// Copyright Epic Games, Inc. All Rights Reserved.

#include "ShooterGameOverMenu.h"

#include "Styling/AppStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void SShooterGameOverMenu::Construct(const FArguments& InArgs)
{
	OnReturnToMenuSelected = InArgs._OnReturnToMenuSelected;

	const FText WinnerText = InArgs._WinnerText.IsEmpty()
		? NSLOCTEXT("Shooter", "ShooterGameOverTitle", "Game Over")
		: InArgs._WinnerText;

	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 34);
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
			.BlurStrength(12.0f)
			.BlurRadius(8)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(0.02f, 0.025f, 0.03f, 0.5f))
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
				.WidthOverride(420.0f)
				[
					SNew(SVerticalBox)

					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					.Padding(0.0f, 0.0f, 0.0f, 24.0f)
					[
						SNew(STextBlock)
						.Font(TitleFont)
						.ColorAndOpacity(TextColor)
						.Justification(ETextJustify::Center)
						.Text(WinnerText)
					]

					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					[
						SNew(SButton)
						.HAlign(HAlign_Center)
						.VAlign(VAlign_Center)
						.ContentPadding(FMargin(20.0f, 14.0f))
						.OnClicked(this, &SShooterGameOverMenu::HandleReturnToMenuClicked)
						[
							SNew(STextBlock)
							.Font(ButtonFont)
							.Text(NSLOCTEXT("Shooter", "ShooterReturnToMenu", "Return to Menu"))
						]
					]
				]
			]
		]
	];
}

FReply SShooterGameOverMenu::HandleReturnToMenuClicked() const
{
	OnReturnToMenuSelected.ExecuteIfBound();
	return FReply::Handled();
}
