// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#include "UMGOutlinerStyle.h"

#include "Styling/SlateStyleRegistry.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/AppStyle.h"
#include "Styling/SlateBrush.h"

TSharedPtr<FSlateStyleSet> FUMGOutlinerStyle::StyleInstance = nullptr;

void FUMGOutlinerStyle::Initialize()
{
	if (!StyleInstance.IsValid())
	{
		StyleInstance = Create();
		FSlateStyleRegistry::RegisterSlateStyle(*StyleInstance);
	}
}

void FUMGOutlinerStyle::Shutdown()
{
	FSlateStyleRegistry::UnRegisterSlateStyle(*StyleInstance);
	ensure(StyleInstance.IsUnique());
	StyleInstance.Reset();
}

FName FUMGOutlinerStyle::GetStyleSetName()
{
	static FName StyleSetName(TEXT("UMGOutlinerStyle"));
	return StyleSetName;
}

TSharedRef<FSlateStyleSet> FUMGOutlinerStyle::Create()
{
	TSharedRef<FSlateStyleSet> Style = MakeShareable(new FSlateStyleSet("UMGOutlinerStyle"));
	Style->Set("UMGOutliner.PluginAction", new FSlateBrush(*FAppStyle::GetBrush("LevelEditor.Tabs.Outliner")));

	return Style;
}

void FUMGOutlinerStyle::ReloadTextures()
{
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().GetRenderer()->ReloadTextureResources();
	}
}

const ISlateStyle& FUMGOutlinerStyle::Get()
{
	return *StyleInstance;
}
