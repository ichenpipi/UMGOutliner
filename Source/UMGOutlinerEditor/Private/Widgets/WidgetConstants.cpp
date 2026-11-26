// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#include "WidgetConstants.h"

#include "Math/Color.h"
#include "Math/UnrealMathUtility.h"
#include "Styling/AppStyle.h"
#include "UObject/NameTypes.h"

const FName WidgetConstants::PropertyFontStyle(TEXT("PropertyWindow.NormalFont"));

const FName WidgetConstants::CategoryFontStyle(TEXT("DetailsView.CategoryFontStyle"));

FSlateColor WidgetConstants::GetRowBackgroundColor(int32 InIndentLevel, bool bIsHovered)
{
	// 按缩进调整亮度，每六层回到主题底色
	constexpr uint8 IndentBrightnessOffsets[] = {0, 4, 6, 10, 6, 4};
	const int32 IndentLevel = FMath::Max(InIndentLevel, 0);
	const uint8 BrightnessOffset = IndentBrightnessOffsets[IndentLevel % UE_ARRAY_COUNT(IndentBrightnessOffsets)];

	// 在主题色的 sRGB 通道上应用偏移
	const FName ThemeColor(bIsHovered ? TEXT("Colors.Header") : TEXT("Colors.Panel"));
	const FColor BaseColor = FAppStyle::GetSlateColor(ThemeColor).GetSpecifiedColor().ToFColor(true);
	const FColor BackgroundColor(BaseColor.R + BrightnessOffset, BaseColor.G + BrightnessOffset, BaseColor.B + BrightnessOffset);
	return FSlateColor(FLinearColor::FromSRGBColor(BackgroundColor));
}
