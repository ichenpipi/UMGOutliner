// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "UMGOutlinerEditorSettings.generated.h"

/**
 * UMG Outliner 设置
 */
UCLASS(Config = EditorPerProjectUserSettings)
class UMGOUTLINEREDITOR_API UUMGOutlinerEditorSettings : public UDeveloperSettings
{
	GENERATED_BODY()

	//~ Begin UDeveloperSettings interface
public:
	virtual FName GetCategoryName() const override;
	virtual FText GetSectionText() const override;
	//~ End UDeveloperSettings interface

public:
	UPROPERTY(Config, EditAnywhere, Category = "Widgets Tab", meta = (DisplayName = "Auto Refresh"))
	bool bEnableAutoRefresh = true;

	UPROPERTY(Config, EditAnywhere, Category = "Widgets Tab", meta = (DisplayName = "Include Widgets From WidgetComponents"))
	bool bIncludeWidgetsFromWidgetComponents = true;

	UPROPERTY(Config, EditAnywhere, Category = "Widgets Tab", meta = (DisplayName = "Refresh Every Frame"))
	bool bEnableRefreshEveryFrame = false;

	UPROPERTY(Config, EditAnywhere, Category = "Widgets Tab", meta = (DisplayName = "Preview Text Content"))
	bool bEnablePreviewTextContent = true;

	UPROPERTY(Config, EditAnywhere, Category = "Widgets Tab", meta = (DisplayName = "Widget Visibility Icon Colorization"))
	bool bEnableWidgetVisibilityIconColorization = true;

	UPROPERTY(Config, EditAnywhere, Category = "Widgets Tab", meta = (DisplayName = "Widget Visualization"))
	bool bEnableWidgetVisualization = true;

	UPROPERTY(Config, EditAnywhere, Category = "Widgets Tab", meta = (DisplayName = "Widget Path Visualization"))
	bool bEnableWidgetPathVisualization = false;

	UPROPERTY(Config, EditAnywhere, Category = "Widgets Tab", meta = (DisplayName = "Expand Statistics"))
	bool bExpandStatistics = true;

	UPROPERTY(Config, EditAnywhere, Category = "Widgets Tab", meta = (DisplayName = "Visibility Statistics"))
	bool bEnableSelectedVisibilityStatistics = false;

	UPROPERTY(Config, EditAnywhere, Category = "Widgets Tab", meta = (DisplayName = "Total Visibility Statistics"))
	bool bEnableTotalVisibilityStatistics = false;

	UPROPERTY(Config, EditAnywhere, Category = "Widgets Tab", meta = (DisplayName = "Widget Debug Info"))
	bool bEnableWidgetDebugInfo = false;
};
