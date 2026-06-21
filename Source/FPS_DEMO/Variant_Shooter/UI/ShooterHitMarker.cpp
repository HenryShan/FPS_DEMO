// Copyright Epic Games, Inc. All Rights Reserved.

#include "ShooterHitMarker.h"

#include "Rendering/DrawElements.h"

void SShooterHitMarker::Construct(const FArguments& InArgs)
{
	SetVisibility(EVisibility::HitTestInvisible);
}

FVector2D SShooterHitMarker::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return FVector2D(42.0f, 42.0f);
}

int32 SShooterHitMarker::OnPaint(
	const FPaintArgs& Args,
	const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements,
	int32 LayerId,
	const FWidgetStyle& InWidgetStyle,
	bool bParentEnabled) const
{
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	const FLinearColor MarkerColor(1.0f, 0.0f, 0.0f, 0.5f);
	constexpr float Thickness = 3.0f;
	constexpr float Padding = 4.0f;

	TArray<FVector2D> FirstLine;
	FirstLine.Add(FVector2D(Padding, Padding));
	FirstLine.Add(Size - FVector2D(Padding, Padding));

	TArray<FVector2D> SecondLine;
	SecondLine.Add(FVector2D(Size.X - Padding, Padding));
	SecondLine.Add(FVector2D(Padding, Size.Y - Padding));

	FSlateDrawElement::MakeLines(
		OutDrawElements,
		LayerId,
		AllottedGeometry.ToPaintGeometry(),
		FirstLine,
		ESlateDrawEffect::None,
		MarkerColor,
		true,
		Thickness);

	FSlateDrawElement::MakeLines(
		OutDrawElements,
		LayerId + 1,
		AllottedGeometry.ToPaintGeometry(),
		SecondLine,
		ESlateDrawEffect::None,
		MarkerColor,
		true,
		Thickness);

	return LayerId + 2;
}
