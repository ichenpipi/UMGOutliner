// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#pragma once

#include "HAL/Platform.h"
#include "Styling/SlateColor.h"

class FName;

class WidgetConstants
{
public:
	static const FName PropertyFontStyle;

	static const FName CategoryFontStyle;

	static FSlateColor GetRowBackgroundColor(int32 InIndentLevel, bool bIsHovered);
};
