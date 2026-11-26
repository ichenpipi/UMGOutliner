// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Animation/SmartName.h"
#include "Framework/Views/TreeFilterHandler.h"
#include "Misc/TextFilter.h"
#include "UMGOutlinerEditorSettings.h"
#include "UMGOutlinerWidgetPicker.h"
#include "UMGOutlinerWidgetsTreeRow.h"

typedef STreeView<TSharedPtr<FUMGOutlinerWidgetsTreeItem>> SUMGOutlinerWidgetsTreeView;
typedef TTextFilter<TSharedPtr<FUMGOutlinerWidgetsTreeItem>> TUMGOutlinerWidgetsTextFilter;
typedef TreeFilterHandler<TSharedPtr<FUMGOutlinerWidgetsTreeItem>> TUMGOutlinerWidgetsTreeFilterHandler;

struct FWidgetStatistics
{
	uint64 WidgetNum = 0;
	uint64 RootWidgetNum = 0;
	uint64 UserWidgetNum = 0;
	uint64 CanvasPanelNum = 0;

	void Reset()
	{
		WidgetNum = 0;
		RootWidgetNum = 0;
		UserWidgetNum = 0;
		CanvasPanelNum = 0;
	}

	FString ToString() const
	{
		return FString::Format(
			TEXT("RootWidget: {0}, Widget: {1}, UserWidget: {2}, CanvasPanel: {3}"),
			{
				RootWidgetNum,
				WidgetNum,
				UserWidgetNum,
				CanvasPanelNum
			}
		);
	}
};

class UUMGOutlinerSubsystem;
class SUMGOutlinerDetails;
class SUMGOutlinerAnimations;
class FMenuBuilder;
struct FWorldContext;

class SUMGOutlinerWidgets : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SUMGOutlinerWidgets)
		{
		}

	SLATE_END_ARGS()

	SUMGOutlinerWidgets();

	virtual ~SUMGOutlinerWidgets() override;

	void Construct(const FArguments& InArgs);

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	void OnEndPIE(const bool bIsSimulating);

private:
	UUMGOutlinerEditorSettings& Settings = *GetMutableDefault<UUMGOutlinerEditorSettings>();

#if UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER
	TSharedPtr<FUMGOutlinerWidgetPicker> WidgetPicker;
#endif // UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER

	TSharedPtr<SSearchBox> SearchBoxPtr;

	TSharedPtr<TUMGOutlinerWidgetsTextFilter> WidgetsTextFilterPtr;
	TSharedPtr<TUMGOutlinerWidgetsTreeFilterHandler> WidgetsFilterHandlerPtr;

	TSharedPtr<SUMGOutlinerWidgetsTreeView> WidgetsTreeViewPtr;
	TArray<TSharedPtr<FUMGOutlinerWidgetsTreeItem>> WidgetsTreeViewRoots;
	TArray<TSharedPtr<FUMGOutlinerWidgetsTreeItem>> WidgetsTreeItemsSource;

	TArray<TWeakObjectPtr<UWidget>> WidgetsRoots;

	int32 TargetWorldIndex = 0;
	TWeakObjectPtr<UWorld> UserChosenWorld;

	TWeakPtr<FUMGOutlinerWidgetsTreeItem> SelectedItemData;

	TSet<TWeakObjectPtr<UWidget>> SelectedWidgetSet;
	TArray<TWeakPtr<FUMGOutlinerWidgetsTreeItem>> SelectedItemDataArray;

	mutable TSet<TWeakObjectPtr<UWidget>> ExpandedWidgetSet;
	mutable TArray<TWeakPtr<FUMGOutlinerWidgetsTreeItem>> ExpandedItemDataArray;

	FWidgetStatistics WidgetStatistics;

	float RefreshTime = 0.0f;

private:
	void GetTreeViewItemFilteringStrings(TSharedPtr<FUMGOutlinerWidgetsTreeItem> InItemData, OUT TArray<FString>& OutArray);
	void GetTreeViewItemChildren(TSharedPtr<FUMGOutlinerWidgetsTreeItem> InItemData, OUT TArray<TSharedPtr<FUMGOutlinerWidgetsTreeItem>>& OutChildren);
	TSharedRef<ITableRow> OnTreeViewGenerateRow(TSharedPtr<FUMGOutlinerWidgetsTreeItem> InItemData, const TSharedRef<STableViewBase>& InOwnerTableView);
	void OnTreeViewItemsRebuilt();
	FText GetTreeViewFilterText() const;
	void OnTreeViewSelectionChanged(TSharedPtr<FUMGOutlinerWidgetsTreeItem> InItemData, ESelectInfo::Type SelectInfo);
	void OnTreeViewExpansionChanged(TSharedPtr<FUMGOutlinerWidgetsTreeItem> InItemData, bool bIsExpand);
	void OnTreeViewSetExpansionRecursive(TSharedPtr<FUMGOutlinerWidgetsTreeItem> InItemData, bool bIsExpand);
	void OnTreeViewMouseButtonDoubleClick(TSharedPtr<FUMGOutlinerWidgetsTreeItem> InItemData);
	FReply OnTreeViewKeyDownHandler(const FGeometry&, const FKeyEvent& InKeyEvent) const;
	TSharedPtr<SWidget> OnTreeViewContextMenuOpening() const;
	void SetTreeViewItemExpansion(const TSharedPtr<FUMGOutlinerWidgetsTreeItem> InItemData, const bool bIsExpand, const bool bIsRecursive = true) const;
	void ClearTreeViewExpansion() const;

	FText GetSearchBoxHintText() const;
	void OnSearchBoxTextChanged(const FText& InSearchText);

	EVisibility GetClearButtonVisibility() const;
	FReply OnClearButtonClick();

	FReply OnRefreshButtonClick();

	ECheckBoxState GetAutoRefreshToggleCheckState() const;
	void OnAutoRefreshToggleCheckStateChanged(ECheckBoxState CheckState);
	FText GetAutoRefreshToggleToolTipText() const;

	bool IsInPickingMode() const;
	void SetEnablePickingMode(const bool bEnablePickingMode) const;
	ECheckBoxState GetPickingModeToggleCheckState() const;
	void OnPickingModeToggleCheckStateChanged(ECheckBoxState CheckState);
	FText GetPickingModeToggleToolTipText() const;
	FText GetPickingModeToggleText() const;
#if UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER
	void OnWidgetPickerPickedWidget(TWeakObjectPtr<UWidget> InWidget);
	void OnWidgetPickerPickingEnded();
#endif // UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER

	TSharedRef<SWidget> OnGetSettingsMenuContent();
	void BuildWorldPickerMenu(FMenuBuilder& MenuBuilder);
	void OnSelectWorld(TWeakObjectPtr<UWorld> InWorld);
	bool IsWorldChecked(TWeakObjectPtr<UWorld> InWorld) const;
	void ChooseTargetWorld();
	static FText GetWorldDescription(const FWorldContext& WorldContext);

	FReply OnStatisticsButtonClick();
	const FSlateBrush* GetStatisticsButtonImage() const;
	EVisibility GetTotalStatisticsVisibility() const;
	FText GetTotalStatisticsText() const;
	EVisibility GetSelectedStatisticsVisibility() const;
	FText GetSelectedStatisticsText() const;

private:
	void FetchRootUserWidgets();
	void FetchRootUserWidgetsFromWidgetComponents();

	void GetRootUserWidgets(OUT TArray<UUserWidget*>& OutUserWidgets) const;

	void OnWidgetSelectionChanged(const TWeakObjectPtr<UWidget> InWidget);

	void SetWidgetDetails(const TWeakObjectPtr<UWidget> InWidget) const;
	void OnWidgetDetailsFinishedChangingProperties(const TObjectPtr<UWidget> InWidget, const FPropertyChangedEvent& InPropertyChangedEvent) const;

	void SetWidgetAnimations(const TWeakObjectPtr<UWidget> InWidget) const;

	void SetWidgetVisualization(const TWeakObjectPtr<UWidget> InWidget) const;
	void RefreshWidgetVisualization() const;

public:
	void FocusToTreeView() const;

	void SetSelection(const TWeakObjectPtr<UWidget> InWidget);
	void ClearSelection() const;
	void ScrollToSelection() const;

	void Clear();

	void Refresh();

	void SetTargetWorldIndex(const int32 InWorldIndex);

private:
	static bool CheckGameWorld(const int32 InWorldIndex);

	static UUMGOutlinerSubsystem* GetUMGOutlinerSubsystem(const int32 InWorldIndex);

	static SUMGOutlinerDetails* GetUMGOutlinerDetails();

	static SUMGOutlinerAnimations* GetUMGOutlinerAnimations();
};
