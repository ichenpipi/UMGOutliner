// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "UMGOutlinerEditorSettings.h"
#include "Widgets/Views/SListView.h"
#include "Components/Widget.h"

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#pragma region FUMGOutlinerWidgetsTreeItem

struct FUMGOutlinerWidgetsTreeItem : public TSharedFromThis<FUMGOutlinerWidgetsTreeItem>
{
private:
	bool bIsRootWidget = false;

	bool bIsUserWidget = false;
	bool bIsCanvasPanel = false;

	bool bIsTextWidget = false;

	bool bIsItemExpanded = false;
	bool bIsItemSelected = false;

public:
	TWeakObjectPtr<UWidget> Widget;

	TWeakObjectPtr<class UWidgetComponent> WidgetComponent;

	TWeakPtr<FUMGOutlinerWidgetsTreeItem> Parent;

	TArray<TSharedPtr<FUMGOutlinerWidgetsTreeItem>> Children;

	FText WidgetName;

	FText CustomDisplayName;

	TArray<FString> CustomTags;

public:
	void Init(
		const TSharedPtr<FUMGOutlinerWidgetsTreeItem>& InParent,
		UWidget* InWidget, UWidgetComponent* InWidgetComponent,
		const TSet<TWeakObjectPtr<UWidget>>& InExpandedWidgetSet, OUT TArray<TWeakPtr<FUMGOutlinerWidgetsTreeItem>>& OutExpandedItemDataArray,
		const TSet<TWeakObjectPtr<UWidget>>& InSelectedWidgetSet, OUT TArray<TWeakPtr<FUMGOutlinerWidgetsTreeItem>>& OutSelectedItemDataArray,
		OUT struct FWidgetStatistics& OutWidgetStatistics
	);

	void GetFilteringStrings(OUT TArray<FString>& OutArray) const;

	void GetChildren(OUT TArray<TSharedPtr<FUMGOutlinerWidgetsTreeItem>>& OutChildren) const;

	int GetChildrenNum() const;

	int GetVisibleChildrenNum() const;

	FString GetWidgetName() const;

	FString GetWidgetClassName() const;

	bool IsWidgetVisible() const;

	bool IsWidgetVolatile() const;

	void GetWidgetStatistics(OUT struct FWidgetStatistics& OutWidgetStatistics) const;

	void GetWidgetStatistics(OUT struct FWidgetStatistics& OutWidgetStatistics, const bool bOnlyVisibleInHierarchy) const;

	bool HasAssetData() const;

	FAssetData GetAssetData() const;

	FString GetAssetName() const;

	bool IsRootWidget() const { return bIsRootWidget; }

	bool IsUserWidget() const { return bIsUserWidget; }

	bool IsTextWidget() const { return bIsTextWidget; }

	void SetItemExpansion(const bool bInIsExpanded) { bIsItemExpanded = bInIsExpanded; }

	bool IsItemExpanded() const { return bIsItemExpanded; }

	void SetItemSelection(const bool bInIsSelected) { bIsItemSelected = bInIsSelected; }

	bool IsItemSelected() const { return bIsItemSelected; }

private:
	void FillWidgetStatistics(OUT struct FWidgetStatistics& OutWidgetStatistics) const;
};

#pragma endregion FUMGOutlinerWidgetsTreeItem

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#pragma region SUMGOutlinerWidgetsTreeRow

class SUMGOutlinerWidgetsTreeRow : public STableRow<TSharedPtr<FUMGOutlinerWidgetsTreeItem>>
{
public:
	SLATE_BEGIN_ARGS(SUMGOutlinerWidgetsTreeRow)
		{
		}

		SLATE_ATTRIBUTE(FText, HighlightText)
	SLATE_END_ARGS()

public:
	virtual ~SUMGOutlinerWidgetsTreeRow() override
	{
	};

	void Construct(
		const FArguments& InArgs,
		const TSharedPtr<FUMGOutlinerWidgetsTreeItem>& InItemData,
		const TSharedRef<STableViewBase>& InTableView
	);

private:
	TSharedPtr<FUMGOutlinerWidgetsTreeItem> ItemData;

	ESlateVisibility OriginalWidgetVisibility = ESlateVisibility::HitTestInvisible;

	UUMGOutlinerEditorSettings& Settings = *GetMutableDefault<UUMGOutlinerEditorSettings>();

private:
	const FSlateBrush* GetWidgetIcon() const;
	FText GetWidgetIconTooltipText() const;

	FText GetTitleText() const;
	FSlateColor GetTitleTextColor() const;

	EVisibility GetSubtitleVisibility() const;
	FText GetSubtitleText() const;
	FSlateColor GetSubtitleTextColor() const;

	FText GetTagsText() const;
	FText GetTagsTooltipText() const;

	EVisibility GetDebugInfoVisibility() const;
	FText GetDebugInfoText() const;
	FText GetDebugInfoTooltipText() const;

	EVisibility GetAssetNavigateVisibility() const;
	FText GetAssetNavigateText() const;
	FText GetAssetNavigateTooltipText() const;
	void OnAssetNavigate() const;

	FText GetWidgetVisibilityBrush() const;
	FSlateColor GetWidgetVisibilityBrushColor() const;
	FText GetWidgetVisibilityTooltipText() const;
	FReply OnWidgetVisibilityButtonClick();
};

#pragma endregion SUMGOutlinerWidgetsTreeRow
