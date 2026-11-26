// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#include "UMGOutlinerWidgets.h"

#include "UMGOutlinerEditor.h"
#include "UMGOutlinerAnimations.h"
#include "UMGOutlinerDetails.h"
#include "UMGOutlinerSubsystem.h"
#include "Misc/UMGOutlinerUtils.h"
#include "SlateOptMacros.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Text/STextBlock.h"
#include "PropertyEditorModule.h"
#include "IDetailsView.h"
#include "PropertyHandle.h"
#include "Modules/ModuleManager.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBorder.h"
#include "Widgets/Views/SHeaderRow.h"
#include "Widgets/Views/STableRow.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Blueprint/UserWidget.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "LevelEditor.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/WidgetComponent.h"
#include "Styling/SlateIconFinder.h"
#include "HAL/PlatformApplicationMisc.h"

#define LOCTEXT_NAMESPACE "UMGOutlinerEditorModule"

SUMGOutlinerWidgets::SUMGOutlinerWidgets()
{
	FEditorDelegates::EndPIE.AddRaw(this, &SUMGOutlinerWidgets::OnEndPIE);
}

SUMGOutlinerWidgets::~SUMGOutlinerWidgets()
{
	if (SUMGOutlinerDetails* DetailsView = GetUMGOutlinerDetails())
	{
		DetailsView->OnFinishedChangingProperties.RemoveAll(this);
	}
	FEditorDelegates::EndPIE.RemoveAll(this);
}

#pragma region Construct

void SUMGOutlinerWidgets::Construct(const FArguments& InArgs)
{
#if UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER
	// 创建控件拾取器
	WidgetPicker = MakeShareable(new FUMGOutlinerWidgetPicker());
	WidgetPicker->OnPickedWidgetDelegate.AddRaw(this, &SUMGOutlinerWidgets::OnWidgetPickerPickedWidget);
	WidgetPicker->OnPickingEndedDelegate.AddRaw(this, &SUMGOutlinerWidgets::OnWidgetPickerPickingEnded);
#endif // UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER

	// 搜索文本过滤器
	WidgetsTextFilterPtr = MakeShareable(new TUMGOutlinerWidgetsTextFilter(
			TUMGOutlinerWidgetsTextFilter::FItemToStringArray::CreateSP(this, &SUMGOutlinerWidgets::GetTreeViewItemFilteringStrings))
	);

	// 搜索
	WidgetsFilterHandlerPtr = MakeShareable(new TUMGOutlinerWidgetsTreeFilterHandler());
	WidgetsFilterHandlerPtr->SetFilter(WidgetsTextFilterPtr.Get());
	WidgetsFilterHandlerPtr->SetRootItems(&WidgetsTreeViewRoots, &WidgetsTreeItemsSource);
	WidgetsFilterHandlerPtr->SetGetChildrenDelegate(TUMGOutlinerWidgetsTreeFilterHandler::FOnGetChildren::CreateRaw(this, &SUMGOutlinerWidgets::GetTreeViewItemChildren));

	// 控件树
	SAssignNew(WidgetsTreeViewPtr, SUMGOutlinerWidgetsTreeView)
	.SelectionMode(ESelectionMode::Single)
	.ClearSelectionOnClick(true)
	.HighlightParentNodesForSelection(true)
	.OnGetChildren(WidgetsFilterHandlerPtr.ToSharedRef(), &TUMGOutlinerWidgetsTreeFilterHandler::OnGetFilteredChildren)
	.OnGenerateRow(this, &SUMGOutlinerWidgets::OnTreeViewGenerateRow)
	.OnItemsRebuilt(this, &SUMGOutlinerWidgets::OnTreeViewItemsRebuilt)
	.OnSelectionChanged(this, &SUMGOutlinerWidgets::OnTreeViewSelectionChanged)
	.OnExpansionChanged(this, &SUMGOutlinerWidgets::OnTreeViewExpansionChanged)
	.OnSetExpansionRecursive(this, &SUMGOutlinerWidgets::OnTreeViewSetExpansionRecursive)
	.OnMouseButtonDoubleClick(this, &SUMGOutlinerWidgets::OnTreeViewMouseButtonDoubleClick)
	.OnKeyDownHandler(this, &SUMGOutlinerWidgets::OnTreeViewKeyDownHandler)
	.OnContextMenuOpening(this, &SUMGOutlinerWidgets::OnTreeViewContextMenuOpening)
	.TreeItemsSource(&WidgetsTreeItemsSource);

	// 绑定搜索
	WidgetsFilterHandlerPtr->SetTreeView(WidgetsTreeViewPtr.Get());

	// 创建视图
	this->ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("ToolPanel.GroupBorder"))
		.BorderBackgroundColor(FLinearColor::Gray)
		[
			SNew(SVerticalBox)

			// 垂直布局
			+ SVerticalBox::Slot()
			.Padding(0.5f)
			.FillHeight(1.0f)
			[
				SNew(SSplitter)
				+ SSplitter::Slot()
				.Value(0.5f)
				[
					SNew(SVerticalBox)

					// 工具栏
					+ SVerticalBox::Slot()
					.Padding(1.0f)
					.AutoHeight()
					[
						SNew(SHorizontalBox)

						// 搜索框
						+ SHorizontalBox::Slot()
						.FillWidth(1.0f)
						[
							SAssignNew(SearchBoxPtr, SSearchBox)
							.HintText(this, &SUMGOutlinerWidgets::GetSearchBoxHintText)
							.OnTextChanged(this, &SUMGOutlinerWidgets::OnSearchBoxTextChanged)
						]

						// 清除按钮
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.Padding(FMargin(4.0f, 0.0f, 0.0f, 0.0f))
						[
							SNew(SButton)
							.Visibility_Raw(this, &SUMGOutlinerWidgets::GetClearButtonVisibility)
							.ToolTipText(LOCTEXT("ClearWidgetTreeToolTip", "Clear the widget tree view."))
							.OnClicked(this, &SUMGOutlinerWidgets::OnClearButtonClick)
							.HAlign(HAlign_Center)
							.VAlign(VAlign_Center)
							[
								SNew(SImage)
								.Image(FAppStyle::GetBrush("Icons.Delete"))
								.DesiredSizeOverride(FVector2D(14.0f, 14.0f))
							]
						]

						// 刷新按钮
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.Padding(FMargin(4.0f, 0.0f, 0.0f, 0.0f))
						[
							SNew(SButton)
							.ToolTipText(LOCTEXT("RefreshWidgetTreeToolTip", "Manually refresh the widget tree view."))
							.OnClicked(this, &SUMGOutlinerWidgets::OnRefreshButtonClick)
							.HAlign(HAlign_Center)
							.VAlign(VAlign_Center)
							[
								SNew(SImage)
								.Image(FAppStyle::GetBrush("Icons.Refresh"))
								.DesiredSizeOverride(FVector2D(14.0f, 14.0f))
							]
						]

						// 自动刷新开关
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.Padding(FMargin(2.0f, 0.0f, 0.0f, 0.0f))
						[
							SNew(SCheckBox)
							.Type(ESlateCheckBoxType::ToggleButton)
							.Style(FCoreStyle::Get(), "ToggleButtonCheckbox")
							.IsChecked(this, &SUMGOutlinerWidgets::GetAutoRefreshToggleCheckState)
							.OnCheckStateChanged(this, &SUMGOutlinerWidgets::OnAutoRefreshToggleCheckStateChanged)
							.ToolTipText(this, &SUMGOutlinerWidgets::GetAutoRefreshToggleToolTipText)
							[
								SNew(SHorizontalBox)
								// 图标
								+ SHorizontalBox::Slot()
								.AutoWidth()
								.VAlign(VAlign_Center)
								[
									SNew(SImage)
									.Image(FAppStyle::GetBrush("Icons.Refresh"))
									.DesiredSizeOverride(FVector2D(14.0f, 14.0f))
								]
								// 文本
								+ SHorizontalBox::Slot()
								.Padding(FMargin(4.0f, 0.0f, 0.0f, 0.0f))
								.AutoWidth()
								.VAlign(VAlign_Center)
								[
									SNew(STextBlock)
									.Text(LOCTEXT("AutoRefresh", "Auto Refresh"))
								]
							]
						]

						// 拾取模式开关
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.Padding(FMargin(2.0f, 0.0f, 0.0f, 0.0f))
						[
							SNew(SCheckBox)
							.Type(ESlateCheckBoxType::ToggleButton)
							.Style(FCoreStyle::Get(), "ToggleButtonCheckbox")
							.IsChecked(this, &SUMGOutlinerWidgets::GetPickingModeToggleCheckState)
							.OnCheckStateChanged(this, &SUMGOutlinerWidgets::OnPickingModeToggleCheckStateChanged)
							.ToolTipText(this, &SUMGOutlinerWidgets::GetPickingModeToggleToolTipText)
							[
								SNew(SHorizontalBox)
								// 图标
								+ SHorizontalBox::Slot()
								.AutoWidth()
								.VAlign(VAlign_Center)
								[
									SNew(SImage)
									.Image(FAppStyle::GetBrush("EditorViewport.SelectMode"))
								]
								// 文本
								+ SHorizontalBox::Slot()
								.Padding(FMargin(4.0f, 0.0f, 0.0f, 0.0f))
								.AutoWidth()
								.VAlign(VAlign_Center)
								[
									SNew(STextBlock)
									.Text(this, &SUMGOutlinerWidgets::GetPickingModeToggleText)
								]
							]
						]

						// 设置按钮
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.Padding(FMargin(2.0f, 0.0f, 0.0f, 0.0f))
						[
							SNew(SComboButton)
							.HasDownArrow(false)
							.ContentPadding(0.0f)
							.ButtonStyle(FAppStyle::Get(), "SimpleButton")
							.OnGetMenuContent(this, &SUMGOutlinerWidgets::OnGetSettingsMenuContent)
							.ButtonContent()
							[
								// 图标
								SNew(SImage)
								.Image(FAppStyle::Get().GetBrush("Icons.Toolbar.Settings"))
								.ColorAndOpacity(FSlateColor::UseForeground())
							]
						]
					]

					// 控件树
					+ SVerticalBox::Slot()
					.Padding(3.0f)
					.FillHeight(1.0f)
					[
						SNew(SBorder)
						.Padding(0.0f)
						.BorderImage(FAppStyle::GetBrush("NoBrush"))
						[
							SNew(SScrollBorder, WidgetsTreeViewPtr.ToSharedRef())
							[
								WidgetsTreeViewPtr.ToSharedRef()
							]
						]
					]

					// 统计栏
					+ SVerticalBox::Slot()
					.Padding(FMargin(3.0f, 1.0f, 3.0f, 1.0f))
					.AutoHeight()
					[
						// 标题行
						SNew(SVerticalBox)
						+ SVerticalBox::Slot()
						[
							SNew(SHorizontalBox)

							// 标题
							+ SHorizontalBox::Slot()
							.VAlign(VAlign_Center)
							.AutoWidth()
							[
								SNew(STextBlock)
								.Text(LOCTEXT("Statistics", "Statistics"))
								.TextStyle(FAppStyle::Get(), "Menu.Heading")
							]

							// 展开按钮
							+ SHorizontalBox::Slot()
							.VAlign(VAlign_Center)
							.Padding(FMargin(3.0f, 0.0f, 0.0f, 0.0f))
							.AutoWidth()
							[
								SNew(SButton)
								.ButtonColorAndOpacity(FLinearColor{1.0f, 1.0f, 1.0f, 0.2f})
								.OnClicked(this, &SUMGOutlinerWidgets::OnStatisticsButtonClick)
								[
									SNew(SImage)
									.Image(this, &SUMGOutlinerWidgets::GetStatisticsButtonImage)
									.ColorAndOpacity(FLinearColor{1.0f, 1.0f, 1.0f, 0.4f})
									.DesiredSizeOverride(FVector2D(6.0f, 6.0f))
								]
							]
						]

						// 统计1
						+ SVerticalBox::Slot()
						.Padding(FMargin(0.0f, 0.0f, 0.0f, 0.0f))
						[
							SNew(SHorizontalBox)
							.Visibility(this, &SUMGOutlinerWidgets::GetTotalStatisticsVisibility)
							// 标题
							+ SHorizontalBox::Slot()
							.MinWidth(60.0f)
							.MaxWidth(60.0f)
							.Padding(FMargin(0.0f, 0.0f, 10.0f, 0.0f))
							[
								SNew(STextBlock)
								.Text(LOCTEXT("Total", "Total"))
								.Font(FAppStyle::Get().GetFontStyle("SmallFontBold"))
								.ColorAndOpacity(FStyleColors::AccentGray)
							]
							// 内容
							+ SHorizontalBox::Slot()
							.AutoWidth()
							[
								SNew(STextBlock)
								.Text(this, &SUMGOutlinerWidgets::GetTotalStatisticsText)
								.TextStyle(FAppStyle::Get(), "SmallText")
								.ColorAndOpacity(FStyleColors::AccentGray)
							]
						]

						// 统计2
						+ SVerticalBox::Slot()
						.Padding(FMargin(0.0f, 1.0f, 0.0f, 0.0f))
						[
							SNew(SHorizontalBox)
							.Visibility(this, &SUMGOutlinerWidgets::GetSelectedStatisticsVisibility)
							// 标题
							+ SHorizontalBox::Slot()
							.MinWidth(60.0f)
							.MaxWidth(60.0f)
							.Padding(FMargin(0.0f, 0.0f, 10.0f, 0.0f))
							[
								SNew(STextBlock)
								.Text(LOCTEXT("Selected", "Selected"))
								.Font(FAppStyle::Get().GetFontStyle("SmallFontBold"))
								.ColorAndOpacity(FStyleColors::AccentGray)
							]
							// 内容
							+ SHorizontalBox::Slot()
							.AutoWidth()
							[
								SNew(STextBlock)
								.Text(this, &SUMGOutlinerWidgets::GetSelectedStatisticsText)
								.TextStyle(FAppStyle::Get(), "SmallText")
								.ColorAndOpacity(FStyleColors::AccentGray)
							]
						]
					]
				]
			]
		]
	];

	// 首次打开面板时收集已经挂载到 PIE 视口的控件
	Refresh();
}

#pragma endregion Construct

void SUMGOutlinerWidgets::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
}

void SUMGOutlinerWidgets::OnEndPIE(const bool bIsSimulating)
{
	UE_LOG(LogTemp, Log, TEXT("[UMGOutliner][SUMGOutlinerWidgets] OnEndPIE() > bIsSimulating: %d"), bIsSimulating);
	// 延迟一帧执行
	TWeakPtr<SUMGOutlinerWidgets> WeakPtr = SharedThis(this);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakPtr](float DeltaTime)-> bool
	{
		// 视口销毁后清空控件树
		const TSharedPtr<SUMGOutlinerWidgets> SharedPtr = WeakPtr.Pin();
		if (SharedPtr.IsValid())
		{
			if (!GEditor->GetPIEWorldContext(SharedPtr->TargetWorldIndex))
			{
				SharedPtr->Clear();
			}
		}
		// 返回false表示只执行一次
		return false;
	}));
}

#pragma region TreeView

void SUMGOutlinerWidgets::GetTreeViewItemFilteringStrings(TSharedPtr<FUMGOutlinerWidgetsTreeItem> InItemData, OUT TArray<FString>& OutArray)
{
	if (InItemData.IsValid())
	{
		InItemData->GetFilteringStrings(OutArray);
	}
}

void SUMGOutlinerWidgets::GetTreeViewItemChildren(TSharedPtr<FUMGOutlinerWidgetsTreeItem> InItemData, OUT TArray<TSharedPtr<FUMGOutlinerWidgetsTreeItem>>& OutChildren)
{
	if (InItemData.IsValid())
	{
		InItemData->GetChildren(OutChildren);
	}
}

TSharedRef<ITableRow> SUMGOutlinerWidgets::OnTreeViewGenerateRow(TSharedPtr<FUMGOutlinerWidgetsTreeItem> InItemData, const TSharedRef<STableViewBase>& InOwnerTableView)
{
	return SNew(SUMGOutlinerWidgetsTreeRow, InItemData, InOwnerTableView)
		.HighlightText(this, &SUMGOutlinerWidgets::GetTreeViewFilterText);
}

void SUMGOutlinerWidgets::OnTreeViewItemsRebuilt()
{
}

FText SUMGOutlinerWidgets::GetTreeViewFilterText() const
{
	return WidgetsTextFilterPtr->GetRawFilterText();
}

void SUMGOutlinerWidgets::OnTreeViewSelectionChanged(TSharedPtr<FUMGOutlinerWidgetsTreeItem> InItemData, ESelectInfo::Type SelectInfo)
{
	// 退出拾取模式
	if (SelectInfo != ESelectInfo::Type::Direct)
	{
		SetEnablePickingMode(false);
	}

	// 记录选择项
	SelectedItemData = InItemData;

	// 更新选择
	if (InItemData.IsValid())
	{
		OnWidgetSelectionChanged(InItemData->Widget);
	}
	else
	{
		OnWidgetSelectionChanged(nullptr);
	}
}

void SUMGOutlinerWidgets::OnTreeViewExpansionChanged(TSharedPtr<FUMGOutlinerWidgetsTreeItem> InItemData, bool bIsExpand)
{
	if (InItemData.IsValid())
	{
		InItemData->SetItemExpansion(bIsExpand);
		// 记录展开状态
		if (bIsExpand)
		{
			ExpandedWidgetSet.Add(InItemData->Widget);
		}
		else
		{
			ExpandedWidgetSet.Remove(InItemData->Widget);
		}
	}
}

void SUMGOutlinerWidgets::OnTreeViewSetExpansionRecursive(
	TSharedPtr<FUMGOutlinerWidgetsTreeItem> InItemData,
	bool bIsExpand
)
{
	if (InItemData.IsValid())
	{
		SetTreeViewItemExpansion(InItemData, bIsExpand);
	}
}

void SUMGOutlinerWidgets::OnTreeViewMouseButtonDoubleClick(TSharedPtr<FUMGOutlinerWidgetsTreeItem> InItemData)
{
	if (InItemData.IsValid())
	{
		SetTreeViewItemExpansion(InItemData, !InItemData->IsItemExpanded());
	}
}

FReply SUMGOutlinerWidgets::OnTreeViewKeyDownHandler(const FGeometry&, const FKeyEvent& InKeyEvent) const
{
	// 按下Esc退出拾取模式
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		if (UUMGOutlinerSubsystem* UMGOutlinerSubsystem = GetUMGOutlinerSubsystem(TargetWorldIndex))
		{
			if (UMGOutlinerSubsystem->IsInPickingMode())
			{
				UMGOutlinerSubsystem->SetEnablePickingMode(false);
				return FReply::Handled();
			}
		}
	}

	return FReply::Unhandled();
}

TSharedPtr<SWidget> SUMGOutlinerWidgets::OnTreeViewContextMenuOpening() const
{
	FMenuBuilder MenuBuilder(true, nullptr);

	const TArray<TSharedPtr<FUMGOutlinerWidgetsTreeItem>> ItemDataArray = WidgetsTreeViewPtr->GetSelectedItems();
	if (ItemDataArray.IsEmpty())
	{
		return MenuBuilder.MakeWidget();
	}

	const TSharedPtr<FUMGOutlinerWidgetsTreeItem> ItemData = ItemDataArray[0];
	if (!ItemData->Widget.IsValid())
	{
		return MenuBuilder.MakeWidget();
	}

	// 当前选中的控件
	const TWeakObjectPtr<UWidget> WidgetWeakPtr = ItemData->Widget;

	// 选择
	MenuBuilder.BeginSection("Selection", LOCTEXT("Selection", "Selection"));
	{
		// 清除选择
		MenuBuilder.AddMenuEntry(
			LOCTEXT("ClearSelection", "Clear Selection"),
			LOCTEXT("ClearSelectionToolTip", "Clear Selection"),
			FSlateIcon(FAppStyle::Get().GetStyleSetName(), TEXT("Icons.Unlock")),
			FUIAction(FExecuteAction::CreateLambda([&]()
			{
				ClearSelection();
			}))
		);
	}
	MenuBuilder.EndSection();

	// 视图
	MenuBuilder.BeginSection("TreeView", LOCTEXT("TreeView", "TreeView"));
	{
		// 展开
		MenuBuilder.AddMenuEntry(
			LOCTEXT("Expand", "Expand (Recursive)"),
			LOCTEXT("ExpandToolTip", "Expand Row Recursively"),
			FSlateIcon(FAppStyle::Get().GetStyleSetName(), TEXT("Icons.FolderOpen")),
			FUIAction(FExecuteAction::CreateRaw(this, &SUMGOutlinerWidgets::SetTreeViewItemExpansion, ItemData, true, true))
		);

		// 折叠
		MenuBuilder.AddMenuEntry(
			LOCTEXT("Collapse", "Collapse (Recursive)"),
			LOCTEXT("CollapseToolTip", "Collapse Row Recursively"),
			FSlateIcon(FAppStyle::Get().GetStyleSetName(), TEXT("Icons.FolderClosed")),
			FUIAction(FExecuteAction::CreateRaw(this, &SUMGOutlinerWidgets::SetTreeViewItemExpansion, ItemData, false, true))
		);

		// 折叠全部
		MenuBuilder.AddMenuEntry(
			LOCTEXT("CollapseAll", "Collapse All"),
			LOCTEXT("CollapseAllToolTip", "Collapse All Rows"),
			FSlateIcon(FAppStyle::Get().GetStyleSetName(), TEXT("Icons.FolderClosed")),
			FUIAction(FExecuteAction::CreateRaw(this, &SUMGOutlinerWidgets::ClearTreeViewExpansion))
		);
	}
	MenuBuilder.EndSection();

	// 控件
	MenuBuilder.BeginSection("Widget", LOCTEXT("Widget", "Widget"));
	{
		// 复制控件名称
		const FString WidgetName = ItemData->GetWidgetName();
		if (!WidgetName.IsEmpty())
		{
			MenuBuilder.AddMenuEntry(
				LOCTEXT("CopyWidgetName", "Copy Widget Name"),
				FText::Format(LOCTEXT("CopyWidgetNameToolTip", "Copy the widget name to the clipboard:\n{0}"), FText::FromString(WidgetName)),
				FSlateIcon(FAppStyle::GetAppStyleSetName(), "GenericCommands.Copy"),
				FUIAction(FExecuteAction::CreateLambda([=]()
				{
					FPlatformApplicationMisc::ClipboardCopy(*WidgetName);
				}))
			);
		}

		// 复制控件类名称
		const FString WidgetClassName = ItemData->GetWidgetClassName();
		if (!WidgetClassName.IsEmpty())
		{
			MenuBuilder.AddMenuEntry(
				LOCTEXT("CopyWidgetClassName", "Copy Widget Class Name"),
				FText::Format(LOCTEXT("CopyWidgetClassNameToolTip", "Copy the widget class name to the clipboard:\n{0}"), FText::FromString(WidgetClassName)),
				FSlateIcon(FAppStyle::GetAppStyleSetName(), "GenericCommands.Copy"),
				FUIAction(FExecuteAction::CreateLambda([=]()
				{
					FPlatformApplicationMisc::ClipboardCopy(*WidgetClassName);
				}))
			);
		}

		// 复制控件路径
		if (!ItemData->IsRootWidget())
		{
			const FString WidgetPath = FUMGOutlinerUtils::GetWidgetPath(ItemData->Widget.Get(), true);
			if (!WidgetPath.IsEmpty())
			{
				MenuBuilder.AddMenuEntry(
					LOCTEXT("CopyWidgetPath", "Copy Widget Path"),
					FText::Format(LOCTEXT("CopyWidgetPathToolTip", "Copy the widget path to the clipboard:\n{0}"), FText::FromString(WidgetPath)),
					FSlateIcon(FAppStyle::GetAppStyleSetName(), "GenericCommands.Copy"),
					FUIAction(FExecuteAction::CreateLambda([=]()
					{
						FPlatformApplicationMisc::ClipboardCopy(*WidgetPath);
					}))
				);
			}
		}

		// 可视性
		MenuBuilder.AddSubMenu(
			LOCTEXT("SetWidgetVisibility", "Set Widget Visibility"),
			FText::Format(LOCTEXT("SetWidgetVisibilityToolTip", "Set the visibility of the widget:\n{0}"), FText::FromString(ItemData->GetWidgetName())),
			FNewMenuDelegate::CreateLambda([=](FMenuBuilder& InSubMenuBuilder)
				{
					struct FVisibilityOption
					{
						ESlateVisibility Visibility;
						FText Label;
						FText ToolTip;
					};
					static const TArray<FVisibilityOption> Options =
					{
						{ESlateVisibility::Visible, LOCTEXT("Visible", "Visible"), LOCTEXT("VisibleToolTip", "Visible and hit-testable (can interact with cursor).")},
						{ESlateVisibility::Collapsed, LOCTEXT("Collapsed", "Collapsed"), LOCTEXT("CollapsedToolTip", "Not visible and takes up no space in the layout (obviously not hit-testable).")},
						{ESlateVisibility::Hidden, LOCTEXT("Hidden", "Hidden"), LOCTEXT("HiddenToolTip", "Not visible but occupies layout space (obviously not hit-testable).")},
						{ESlateVisibility::HitTestInvisible, LOCTEXT("HitTestInvisible", "HitTestInvisible"), LOCTEXT("HitTestInvisibleToolTip", "Visible but not hit-testable (cannot interact with cursor) and children in the hierarchy (if any) are also not hit-testable.")},
						{ESlateVisibility::SelfHitTestInvisible, LOCTEXT("SelfHitTestInvisible", "SelfHitTestInvisible"), LOCTEXT("SelfHitTestInvisibleToolTip", "Visible but not hit-testable (cannot interact with cursor) and doesn't affect hit-testing on children (if any).")},
					};
					for (const auto& [Visibility, Label, ToolTip] : Options)
					{
						InSubMenuBuilder.AddMenuEntry(
							Label,
							ToolTip,
							FSlateIcon(),
							FUIAction(
								FExecuteAction::CreateLambda([=]()
								{
									if (UWidget* Widget = WidgetWeakPtr.Get())
									{
										Widget->SetVisibility(Visibility);
									}
								}),
								FCanExecuteAction(),
								FIsActionChecked::CreateLambda([=]()
								{
									if (UWidget* Widget = WidgetWeakPtr.Get())
									{
										return Widget->GetVisibility() == Visibility;
									}
									return false;
								})
							),
							NAME_None,
							EUserInterfaceActionType::RadioButton
						);
					}
				}
			),
			false,
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Visibility")
		);

		// 调用控件函数
		MenuBuilder.AddSubMenu(
			LOCTEXT("CallWidgetFunction", "Call Widget Function"),
			FText::Format(LOCTEXT("CallWidgetFunctionToolTip", "Call the function of the widget:\n{0}"), FText::FromString(ItemData->GetWidgetName())),
			FNewMenuDelegate::CreateLambda([=](FMenuBuilder& InSubMenuBuilder)
				{
					// ForceLayoutPrepass
					InSubMenuBuilder.AddMenuEntry(
						LOCTEXT("CallWidgetFunctionForceLayoutPrepass", "ForceLayoutPrepass"),
						LOCTEXT("CallWidgetFunctionForceLayoutPrepassToolTip",
						        "Forces a pre-pass. A pre-pass caches the desired size of the widget hierarchy owned by this widget. One pre-pass already happens for every widget before Tick occurs. You only need to perform another pre-pass if you are adding child widgets this frame and want them to immediately be visible this frame."),
						FSlateIcon(FAppStyle::GetAppStyleSetName(), "Debug"),
						FUIAction(FExecuteAction::CreateLambda([=]()
						{
							if (UWidget* Widget = WidgetWeakPtr.Get())
							{
								Widget->ForceLayoutPrepass();
							}
						}))
					);
					// InvalidateLayoutAndVolatility
					InSubMenuBuilder.AddMenuEntry(
						LOCTEXT("CallWidgetFunctionInvalidateLayoutAndVolatility", "InvalidateLayoutAndVolatility"),
						LOCTEXT("CallWidgetFunctionInvalidateLayoutAndVolatilityToolTip", "Invalidates the widget from the view of a layout caching widget that may own this widget. will force the owning widget to redraw and cache children on the next paint pass."),
						FSlateIcon(FAppStyle::GetAppStyleSetName(), "Debug"),
						FUIAction(FExecuteAction::CreateLambda([=]()
						{
							if (UWidget* Widget = WidgetWeakPtr.Get())
							{
								Widget->InvalidateLayoutAndVolatility();
							}
						}))
					);
				}
			),
			false,
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Debug")
		);

		// 调试信息
		MenuBuilder.AddSubMenu(
			LOCTEXT("WidgetDebug", "Widget Debug"),
			LOCTEXT("WidgetDebugToolTip", "Widget Debugging Information"),
			FNewMenuDelegate::CreateLambda([=](FMenuBuilder& InSubMenuBuilder)
				{
					// WidgetNameComparisonIndex
					// ? Usage: NamePrivate.ComparisonIndex.Value == 12345
					const uint32 ComparisonIndex = WidgetWeakPtr->GetFName().GetComparisonIndex().ToUnstableInt();
					InSubMenuBuilder.AddMenuEntry(
						LOCTEXT("CopyWidgetNameComparisonIndex", "Copy Widget Name Comparison Index"),
						FText::Format(LOCTEXT("CopyWidgetNameComparisonIndexToolTip", "Copy the widget name comparison index to the clipboard:\n{0}"), FText::AsNumber(ComparisonIndex, &FNumberFormattingOptions::DefaultNoGrouping())),
						FSlateIcon(FAppStyle::GetAppStyleSetName(), "GenericCommands.Copy"),
						FUIAction(FExecuteAction::CreateLambda([=]()
						{
							FPlatformApplicationMisc::ClipboardCopy(*FString::FromInt(ComparisonIndex));
						}))
					);
				}
			),
			false,
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Debug")
		);
	}
	MenuBuilder.EndSection();

	// Scene
	if (UWidgetComponent* WidgetComponent = ItemData->WidgetComponent.Get())
	{
		MenuBuilder.BeginSection("Scene", LOCTEXT("Scene", "Scene"));
		{
			// 选中Actor
			AActor* Actor = WidgetComponent->GetOwner();
			MenuBuilder.AddMenuEntry(
				LOCTEXT("SelectOwnerActor", "Select Owner Actor"),
				FText::Format(LOCTEXT("SelectOwnerActorToolTip", "Select the owner actor of this widget:\n{0}"), FText::FromString(Actor->GetActorLabel())),
				FSlateIconFinder::FindIconForClass(AActor::StaticClass()),
				FUIAction(FExecuteAction::CreateLambda([=]()
				{
					// 拉起大纲和细节页签
					const FLevelEditorModule& LevelEditorModule = FModuleManager::GetModuleChecked<FLevelEditorModule>("LevelEditor");
					const TSharedPtr<FTabManager> LevelEditorTabManager = LevelEditorModule.GetLevelEditorTabManager();
					LevelEditorTabManager->TryInvokeTab(LevelEditorTabIds::LevelEditorSceneOutliner);
					LevelEditorTabManager->TryInvokeTab(LevelEditorTabIds::LevelEditorSelectionDetails);
					// 选中对象
					GEditor->SelectNone(false, false, false);
					GEditor->SelectActor(Actor, true, true, true);
					GEditor->NoteSelectionChange();
				}))
			);

			// 选中Component
			MenuBuilder.AddMenuEntry(
				LOCTEXT("SelectOwnerComponent", "Select Owner Component"),
				FText::Format(LOCTEXT("SelectOwnerComponentToolTip", "Select the owner component of this widget:\n{0}"), FText::FromString(WidgetComponent->GetName())),
				FSlateIconFinder::FindIconForClass(UWidgetComponent::StaticClass()),
				FUIAction(FExecuteAction::CreateLambda([=]()
				{
					// 拉起大纲和细节页签
					const FLevelEditorModule& LevelEditorModule = FModuleManager::GetModuleChecked<FLevelEditorModule>("LevelEditor");
					const TSharedPtr<FTabManager> LevelEditorTabManager = LevelEditorModule.GetLevelEditorTabManager();
					LevelEditorTabManager->TryInvokeTab(LevelEditorTabIds::LevelEditorSceneOutliner);
					LevelEditorTabManager->TryInvokeTab(LevelEditorTabIds::LevelEditorSelectionDetails);
					// 选中对象
					GEditor->SelectNone(false, false, false);
					GEditor->SelectComponent(WidgetComponent, true, true, true);
					GEditor->NoteSelectionChange();
				}))
			);
		}
		MenuBuilder.EndSection();
	}

	// 资产
	const FAssetData AssetData = ItemData->GetAssetData();
	if (AssetData.IsValid())
	{
		MenuBuilder.BeginSection("Asset", LOCTEXT("Asset", "Asset"));
		{
			// 在内容浏览器中展示资产
			MenuBuilder.AddMenuEntry(
				LOCTEXT("AssetNavigate", "Show Asset"),
				FText::Format(LOCTEXT("AssetNavigateToolTip", "Show asset \"{0}\" in ContentBrowser"), FText::FromName(AssetData.AssetName)),
				FSlateIconFinder::FindIconForClass(UUserWidget::StaticClass()),
				FUIAction(FExecuteAction::CreateLambda([=]()
				{
					FUMGOutlinerUtils::ShowAssetInContentBrowser(AssetData);
				}))
			);

			// 复制资产路径
			const FString AssetObjectPath = AssetData.GetObjectPathString();
			MenuBuilder.AddMenuEntry(
				LOCTEXT("CopyAssetObjectPath", "Copy Asset Object Path"),
				FText::Format(LOCTEXT("CopyAssetObjectPathToolTip", "Copy the asset object path to the clipboard:\n{0}"), FText::FromString(AssetObjectPath)),
				FSlateIcon(FAppStyle::GetAppStyleSetName(), "GenericCommands.Copy"),
				FUIAction(FExecuteAction::CreateLambda([=]()
				{
					FPlatformApplicationMisc::ClipboardCopy(*AssetObjectPath);
				}))
			);
		}
		MenuBuilder.EndSection();
	}

	// 统计
	// MenuBuilder.BeginSection("Statistics", LOCTEXT("Statistics", "Statistics"));
	// {
	// 	FWidgetStatistics Statistics;
	// 	ItemData->GetWidgetStatistics(Statistics);
	// 	MenuBuilder.AddMenuEntry(
	// 		LOCTEXT("CopyWidgetStatistics", "Copy Widget Statistics"),
	// 		FText::Format(
	// 			LOCTEXT("CopyWidgetStatisticsToolTip", "Copy the widget statistics to the clipboard:\n{0}"),
	// 			FText::FromString(Statistics.ToString())
	// 		),
	// 		FSlateIcon(FAppStyle::GetAppStyleSetName(), "GenericCommands.Copy"),
	// 		FUIAction(FExecuteAction::CreateLambda([=]()
	// 		{
	// 			FPlatformApplicationMisc::ClipboardCopy(*Statistics.ToString());
	// 		}))
	// 	);
	// }
	// MenuBuilder.EndSection();

	return MenuBuilder.MakeWidget();
}

void SUMGOutlinerWidgets::SetTreeViewItemExpansion(const TSharedPtr<FUMGOutlinerWidgetsTreeItem> InItemData, const bool bIsExpand, const bool bIsRecursive) const
{
	if (WidgetsTreeViewPtr.IsValid())
	{
		WidgetsTreeViewPtr->SetItemExpansion(InItemData, bIsExpand);
	}

	if (bIsRecursive)
	{
		TArray<TSharedPtr<FUMGOutlinerWidgetsTreeItem>> Children;
		InItemData->GetChildren(Children);
		for (const TSharedPtr<FUMGOutlinerWidgetsTreeItem>& Child : Children)
		{
			SetTreeViewItemExpansion(Child, bIsExpand, true);
		}
	}
}

void SUMGOutlinerWidgets::ClearTreeViewExpansion() const
{
	ExpandedWidgetSet.Empty();
	ExpandedItemDataArray.Empty();
	WidgetsTreeViewPtr->ClearExpandedItems();
}

void SUMGOutlinerWidgets::FocusToTreeView() const
{
	// 聚焦到控件树，确保能够接收到KeyDown事件，用于退出拾取模式
	FSlateApplication::Get().SetKeyboardFocus(WidgetsTreeViewPtr);
}

#pragma endregion TreeView

#pragma region SearchBox

FText SUMGOutlinerWidgets::GetSearchBoxHintText() const
{
	if (RefreshTime == 0.0f)
	{
		return LOCTEXT("FilterWidgets", "Filter Widgets");
	}
	return FText::Format(LOCTEXT("FilterWidgetsWithRefreshCost", "Filter Widgets (Last refresh took {0}ms)"), {RefreshTime});
}

void SUMGOutlinerWidgets::OnSearchBoxTextChanged(const FText& InSearchText)
{
	// 退出拾取模式
	SetEnablePickingMode(false);

	// 设置过滤器
	WidgetsFilterHandlerPtr->SetIsEnabled(!InSearchText.IsEmpty());
	WidgetsTextFilterPtr->SetRawFilterText(InSearchText);
	SearchBoxPtr->SetError(WidgetsTextFilterPtr->GetFilterErrorText());

	// 文本为空意味着取消过滤
	if (InSearchText.IsEmpty())
	{
		// 清空展开状态
		ClearTreeViewExpansion();
	}

	// 刷新控件树
	Refresh();

	// 文本为空意味着取消过滤
	if (InSearchText.IsEmpty())
	{
		// 滚动到选中项
		ScrollToSelection();
	}
}

#pragma endregion SearchBox

#pragma region ClearButton

EVisibility SUMGOutlinerWidgets::GetClearButtonVisibility() const
{
	if (WidgetsTreeViewRoots.Num() > 0)
	{
		return EVisibility::Visible;
	}
	return EVisibility::Collapsed;
}

FReply SUMGOutlinerWidgets::OnClearButtonClick()
{
	// 退出拾取模式
	SetEnablePickingMode(false);

	// 清空控件树
	Clear();

	return FReply::Handled();
}

#pragma endregion ClearButton

#pragma region RefreshButton

FReply SUMGOutlinerWidgets::OnRefreshButtonClick()
{
	if (!CheckGameWorld(TargetWorldIndex))
	{
		return FReply::Handled();
	}

	// 退出拾取模式
	SetEnablePickingMode(false);

	// 刷新控件树
	Refresh();

	return FReply::Handled();
}

#pragma endregion RefreshButton

#pragma region AutoRefreshToggle

ECheckBoxState SUMGOutlinerWidgets::GetAutoRefreshToggleCheckState() const
{
	return Settings.bEnableAutoRefresh ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
}

void SUMGOutlinerWidgets::OnAutoRefreshToggleCheckStateChanged(ECheckBoxState CheckState)
{
	Settings.bEnableAutoRefresh = CheckState == ECheckBoxState::Checked;
	Settings.SaveConfig();

	// 开启自动刷新时主动触发一次刷新
	if (Settings.bEnableAutoRefresh)
	{
		Refresh();
	}
}

FText SUMGOutlinerWidgets::GetAutoRefreshToggleToolTipText() const
{
	return LOCTEXT("AutoRefreshToolTip", "Automatically refresh the tree view when adding or removing widgets.");
};

#pragma endregion AutoRefreshToggle

#pragma region PickingMode

bool SUMGOutlinerWidgets::IsInPickingMode() const
{
#if UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER
	return WidgetPicker->IsInPickingMode();
#else
	if (const UUMGOutlinerSubsystem* UMGOutlinerSubsystem = GetUMGOutlinerSubsystem(TargetWorldIndex))
	{
		return UMGOutlinerSubsystem->IsInPickingMode();
	}
	return false;
#endif // UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER
}

void SUMGOutlinerWidgets::SetEnablePickingMode(const bool bEnablePickingMode) const
{
	if (!CheckGameWorld(TargetWorldIndex))
	{
		return;
	}

#if UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER
	// 设置拾取模式
	WidgetPicker->SetEnablePickingMode(bEnablePickingMode);
	// 弹出通知
	if (bEnablePickingMode)
	{
		FUMGOutlinerUtils::AddNotification(LOCTEXT("PressEscToExitPickingMode", "Press Esc to exit Picking Mode."));
	}
#else
	if (UUMGOutlinerSubsystem* UMGOutlinerSubsystem = GetUMGOutlinerSubsystem(TargetWorldIndex))
	{
		UMGOutlinerSubsystem->SetEnablePickingMode(bEnablePickingMode);
		if (bEnablePickingMode)
		{
			// 弹出通知
			FUMGOutlinerUtils::AddNotification(LOCTEXT("PressEscToExitPickingMode", "Press Esc to exit Picking Mode."));
			// 聚焦到控件树，确保能够接收到KeyDown事件
			FocusToTreeView();
		}
	}
#endif // UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER
}

ECheckBoxState SUMGOutlinerWidgets::GetPickingModeToggleCheckState() const
{
	return IsInPickingMode() ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
};

void SUMGOutlinerWidgets::OnPickingModeToggleCheckStateChanged(ECheckBoxState CheckState)
{
	// 清除搜索
	SearchBoxPtr->SetSearchText(FText::GetEmpty());
	// 开启
	SetEnablePickingMode(CheckState == ECheckBoxState::Checked);
}

FText SUMGOutlinerWidgets::GetPickingModeToggleToolTipText() const
{
	return LOCTEXT("PickingModeToolTip", "Pick hit visible widget in viewport.");
};

FText SUMGOutlinerWidgets::GetPickingModeToggleText() const
{
	if (IsInPickingMode())
	{
		return LOCTEXT("PickingModeExit", "Press Esc to exit Picking Mode");
	}
	return LOCTEXT("PickingMode", "Picking Mode");
};

#if UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER
void SUMGOutlinerWidgets::OnWidgetPickerPickedWidget(const TWeakObjectPtr<UWidget> InWidget)
{
	// 选中控件
	SetSelection(InWidget);
	// 聚焦到控件树，确保能够接收到KeyDown事件
	FocusToTreeView();
}

void SUMGOutlinerWidgets::OnWidgetPickerPickingEnded()
{
	if (WidgetPicker->IsInPickingMode())
	{
		WidgetPicker->SetEnablePickingMode(false);
	}
}
#endif // UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER

#pragma endregion PickingMode

#pragma region SettingsMenu

TSharedRef<SWidget> SUMGOutlinerWidgets::OnGetSettingsMenuContent()
{
	FMenuBuilder MenuBuilder(true, nullptr);

	MenuBuilder.BeginSection("World", LOCTEXT("World", "World"));
	{
		MenuBuilder.AddSubMenu(
			LOCTEXT("ChooseWorldSubMenu", "Choose World"),
			LOCTEXT("ChooseWorldSubMenuToolTip", "Choose the PIE world to inspect in UMGOutliner."),
			FNewMenuDelegate::CreateSP(this, &SUMGOutlinerWidgets::BuildWorldPickerMenu)
		);
	}
	MenuBuilder.EndSection();

	MenuBuilder.BeginSection("Basic", LOCTEXT("Basic", "Basic"));
	{
		// 自动刷新
		MenuBuilder.AddMenuEntry(
			LOCTEXT("AutoRefresh", "Auto Refresh"),
			LOCTEXT("AutoRefreshToolTip", "Automatically refresh the widgets tree view when adding or removing widgets."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Refresh"),
			FUIAction(
				FExecuteAction::CreateLambda([&]()
				{
					Settings.bEnableAutoRefresh = !Settings.bEnableAutoRefresh;
					Settings.SaveConfig();
				}),
				FCanExecuteAction::CreateLambda([&]() { return true; }),
				FIsActionChecked::CreateLambda([&]() { return Settings.bEnableAutoRefresh; })
			),
			NAME_None,
			EUserInterfaceActionType::ToggleButton
		);

		// 每帧刷新
		MenuBuilder.AddMenuEntry(
			LOCTEXT("RefreshEveryFrame", "Refresh Every Frame"),
			LOCTEXT("RefreshEveryFrameToolTip", "Refresh the widgets tree view every frame."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Refresh"),
			FUIAction(
				FExecuteAction::CreateLambda([&]()
				{
					Settings.bEnableRefreshEveryFrame = !Settings.bEnableRefreshEveryFrame;
					Settings.SaveConfig();
				}),
				FCanExecuteAction::CreateLambda([&]() { return true; }),
				FIsActionChecked::CreateLambda([&]() { return Settings.bEnableRefreshEveryFrame; })
			),
			NAME_None,
			EUserInterfaceActionType::ToggleButton
		);

		// 包含WidgetComponent控件
		MenuBuilder.AddMenuEntry(
			LOCTEXT("IncludeWidgetsFromWidgetComponents", "Include Widgets from WidgetComponents"),
			LOCTEXT("IncludeWidgetsFromWidgetComponentsToolTip", "Include widgets from registered screen-space and world-space WidgetComponents."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "ShowFlagsMenu.WidgetComponents"),
			FUIAction(
				FExecuteAction::CreateLambda([&]()
				{
					Settings.bIncludeWidgetsFromWidgetComponents = !Settings.bIncludeWidgetsFromWidgetComponents;
					Settings.SaveConfig();
					// 刷新控件树
					Refresh();
				}),
				FCanExecuteAction::CreateLambda([&]() { return true; }),
				FIsActionChecked::CreateLambda([&]() { return Settings.bIncludeWidgetsFromWidgetComponents; })
			),
			NAME_None,
			EUserInterfaceActionType::ToggleButton
		);
	}
	MenuBuilder.EndSection();

	MenuBuilder.BeginSection("TreeRow", LOCTEXT("TreeRow", "Tree Row"));
	{
		// 文本内容预览
		MenuBuilder.AddMenuEntry(
			LOCTEXT("PreviewTextContent", "Preview Text Content"),
			LOCTEXT("PreviewTextContentToolTip", "Display text content of text widgets on the widget tree row."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.TextEditor"),
			FUIAction(
				FExecuteAction::CreateLambda([&]()
				{
					Settings.bEnablePreviewTextContent = !Settings.bEnablePreviewTextContent;
					Settings.SaveConfig();
				}),
				FCanExecuteAction::CreateLambda([&]() { return true; }),
				FIsActionChecked::CreateLambda([&]() { return Settings.bEnablePreviewTextContent; })
			),
			NAME_None,
			EUserInterfaceActionType::ToggleButton
		);

		// 控件可视图标彩色化
		MenuBuilder.AddMenuEntry(
			LOCTEXT("WidgetVisibilityIconColorization", "Widget Visibility Icon Colorization"),
			LOCTEXT("WidgetVisibilityIconColorizationToolTip", "Draw widget visibility icons into different colors according to the visibility type."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Color"),
			FUIAction(
				FExecuteAction::CreateLambda([&]()
				{
					Settings.bEnableWidgetVisibilityIconColorization = !Settings.bEnableWidgetVisibilityIconColorization;
					Settings.SaveConfig();
				}),
				FCanExecuteAction::CreateLambda([&]() { return true; }),
				FIsActionChecked::CreateLambda([&]() { return Settings.bEnableWidgetVisibilityIconColorization; })
			),
			NAME_None,
			EUserInterfaceActionType::ToggleButton
		);
	}
	MenuBuilder.EndSection();

	MenuBuilder.BeginSection("Visualization", LOCTEXT("Visualization", "Visualization"));
	{
		// 控件可视化
		MenuBuilder.AddMenuEntry(
			LOCTEXT("WidgetVisualization", "Widget Visualization"),
			LOCTEXT("WidgetVisualizationToolTip", "Frame the selected widget on the game viewport."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.SelectInViewport"),
			FUIAction(
				FExecuteAction::CreateLambda([&]()
				{
					Settings.bEnableWidgetVisualization = !Settings.bEnableWidgetVisualization;
					Settings.SaveConfig();
					// 立即应用设置
					RefreshWidgetVisualization();
				}),
				FCanExecuteAction::CreateLambda([&]() { return true; }),
				FIsActionChecked::CreateLambda([&]() { return Settings.bEnableWidgetVisualization; })
			),
			NAME_None,
			EUserInterfaceActionType::ToggleButton
		);

		// 控件可视化
		MenuBuilder.AddMenuEntry(
			LOCTEXT("WidgetPathVisualization", "Widget Path Visualization"),
			LOCTEXT("WidgetPathVisualizationToolTip", "Frame the selected widget and its parents on the game viewport."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "ShowFlagsMenu.SubMenu.Visualize"),
			FUIAction(
				FExecuteAction::CreateLambda([&]()
				{
					Settings.bEnableWidgetPathVisualization = !Settings.bEnableWidgetPathVisualization;
					Settings.SaveConfig();
					// 立即应用设置
					RefreshWidgetVisualization();
				}),
				FCanExecuteAction::CreateLambda([&]() { return Settings.bEnableWidgetVisualization; }),
				FIsActionChecked::CreateLambda([&]() { return Settings.bEnableWidgetPathVisualization; })
			),
			NAME_None,
			EUserInterfaceActionType::ToggleButton
		);
	}
	MenuBuilder.EndSection();

	MenuBuilder.BeginSection("Statistics", LOCTEXT("Statistics", "Statistics"));
	{
		// 统计
		MenuBuilder.AddMenuEntry(
			LOCTEXT("EnableWidgetStatistics", "Enable Widget Statistics"),
			LOCTEXT("EnableWidgetStatisticsToolTip", "Enable the widget statistics panel."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "EditorViewport.ToggleStats"),
			FUIAction(
				FExecuteAction::CreateLambda([&]()
				{
					Settings.bExpandStatistics = !Settings.bExpandStatistics;
					Settings.SaveConfig();
				}),
				FCanExecuteAction::CreateLambda([&]() { return true; }),
				FIsActionChecked::CreateLambda([&]() { return Settings.bExpandStatistics; })
			),
			NAME_None,
			EUserInterfaceActionType::ToggleButton
		);

		// 可视性统计
		MenuBuilder.AddMenuEntry(
			LOCTEXT("TotalVisibilityStatistics", "Total Visibility Statistics"),
			LOCTEXT("TotalVisibilityStatisticsToolTip", "Count all visible widgets."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Profiler.Tab"),
			FUIAction(
				FExecuteAction::CreateLambda([&]()
				{
					Settings.bEnableTotalVisibilityStatistics = !Settings.bEnableTotalVisibilityStatistics;
					Settings.SaveConfig();
				}),
				FCanExecuteAction::CreateLambda([&]() { return Settings.bExpandStatistics; }),
				FIsActionChecked::CreateLambda([&]() { return Settings.bEnableTotalVisibilityStatistics; })
			),
			NAME_None,
			EUserInterfaceActionType::ToggleButton
		);

		// 可视性统计
		MenuBuilder.AddMenuEntry(
			LOCTEXT("SelectedVisibilityStatistics", "Selected Visibility Statistics"),
			LOCTEXT("SelectedVisibilityStatisticsToolTip", "Count all visible widgets under the selected widget."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Profiler.Tab"),
			FUIAction(
				FExecuteAction::CreateLambda([&]()
				{
					Settings.bEnableSelectedVisibilityStatistics = !Settings.bEnableSelectedVisibilityStatistics;
					Settings.SaveConfig();
				}),
				FCanExecuteAction::CreateLambda([&]() { return Settings.bExpandStatistics; }),
				FIsActionChecked::CreateLambda([&]() { return Settings.bEnableSelectedVisibilityStatistics; })
			),
			NAME_None,
			EUserInterfaceActionType::ToggleButton
		);
	}
	MenuBuilder.EndSection();

	MenuBuilder.BeginSection("Debug", LOCTEXT("Debug", "Debug"));
	{
		// 控件调试信息
		MenuBuilder.AddMenuEntry(
			LOCTEXT("WidgetDebugInfo", "Widget Debug Info"),
			LOCTEXT("WidgetDebugInfoToolTip", "Show widget debug info."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "Debug"),
			FUIAction(
				FExecuteAction::CreateLambda([&]()
				{
					Settings.bEnableWidgetDebugInfo = !Settings.bEnableWidgetDebugInfo;
					Settings.SaveConfig();
				}),
				FCanExecuteAction::CreateLambda([&]() { return true; }),
				FIsActionChecked::CreateLambda([&]() { return Settings.bEnableWidgetDebugInfo; })
			),
			NAME_None,
			EUserInterfaceActionType::ToggleButton
		);

		// 复制控件树文本
		MenuBuilder.AddMenuEntry(
			LOCTEXT("CopyWidgetsTextTree", "Copy Widgets Tree (ASCII Tree)"),
			LOCTEXT("CopyWidgetsTextTreeToolTip", "Copy the widgets tree (ASCII tree) text to the clipboard."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "GenericCommands.Copy"),
			FUIAction(FExecuteAction::CreateLambda([this]()
			{
				FPlatformApplicationMisc::ClipboardCopy(*FUMGOutlinerUtils::GetWidgetsTextTree(WidgetsRoots));
			}))
		);
	}
	MenuBuilder.EndSection();

	MenuBuilder.BeginSection("Tools", LOCTEXT("Tools", "Tools"));
	{
		// 控件反射器
		MenuBuilder.AddMenuEntry(
			LOCTEXT("OpenWidgetReflector", "Open Widget Reflector"),
			LOCTEXT("OpenWidgetReflectorToolTip", "Open the Widget Reflector tab."),
			FSlateIcon("WidgetReflectorStyleStyle", "WidgetReflector.TabIcon"),
			FUIAction(FExecuteAction::CreateLambda([&]()
			{
				// 先清除选中
				ClearSelection();
				// 打开控件反射器
				FGlobalTabmanager::Get()->TryInvokeTab(FTabId("WidgetReflector"));
			}))
		);
	}
	MenuBuilder.EndSection();

	return MenuBuilder.MakeWidget();
}

void SUMGOutlinerWidgets::BuildWorldPickerMenu(FMenuBuilder& MenuBuilder)
{
	MenuBuilder.BeginSection("Worlds", LOCTEXT("WorldsHeading", "Worlds"));
	{
		MenuBuilder.AddMenuEntry(
			LOCTEXT("AutoWorld", "Auto"),
			LOCTEXT("AutoWorldToolTip", "Automatically pick the world to display based on context."),
			FSlateIcon(),
			FUIAction(
				FExecuteAction::CreateSP(this, &SUMGOutlinerWidgets::OnSelectWorld, TWeakObjectPtr<UWorld>()),
				FCanExecuteAction(),
				FIsActionChecked::CreateSP(this, &SUMGOutlinerWidgets::IsWorldChecked, TWeakObjectPtr<UWorld>())
			),
			NAME_None,
			EUserInterfaceActionType::RadioButton
		);

		if (GEngine)
		{
			for (const FWorldContext& WorldContext : GEngine->GetWorldContexts())
			{
				UWorld* World = WorldContext.World();
				if (!World || WorldContext.WorldType != EWorldType::PIE)
				{
					continue;
				}

				MenuBuilder.AddMenuEntry(
					GetWorldDescription(WorldContext),
					LOCTEXT("ChooseWorldToolTip", "Display widgets for this world."),
					FSlateIcon(),
					FUIAction(
						FExecuteAction::CreateSP(this, &SUMGOutlinerWidgets::OnSelectWorld, MakeWeakObjectPtr(World)),
						FCanExecuteAction(),
						FIsActionChecked::CreateSP(this, &SUMGOutlinerWidgets::IsWorldChecked, MakeWeakObjectPtr(World))
					),
					NAME_None,
					EUserInterfaceActionType::RadioButton
				);
			}
		}
	}
	MenuBuilder.EndSection();
}

void SUMGOutlinerWidgets::OnSelectWorld(TWeakObjectPtr<UWorld> InWorld)
{
	SetEnablePickingMode(false);
	SetWidgetVisualization(nullptr);
	UserChosenWorld = InWorld;
	Clear();
	Refresh();
}

bool SUMGOutlinerWidgets::IsWorldChecked(TWeakObjectPtr<UWorld> InWorld) const
{
	return UserChosenWorld == InWorld || (InWorld.IsExplicitlyNull() && !UserChosenWorld.IsValid());
}

void SUMGOutlinerWidgets::ChooseTargetWorld()
{
	if (!GEngine)
	{
		return;
	}

	const FWorldContext* TargetWorldContext = nullptr;
	if (UserChosenWorld.IsValid())
	{
		for (const FWorldContext& WorldContext : GEngine->GetWorldContexts())
		{
			if (WorldContext.World() == UserChosenWorld.Get())
			{
				TargetWorldContext = &WorldContext;
				break;
			}
		}
	}

	if (!TargetWorldContext)
	{
		for (const FWorldContext& WorldContext : GEngine->GetWorldContexts())
		{
			UWorld* World = WorldContext.World();
			if (!World || WorldContext.WorldType != EWorldType::PIE)
			{
				continue;
			}

			if (!TargetWorldContext ||
				World->GetNetMode() == NM_Standalone ||
				(World->GetNetMode() == NM_Client &&
					(TargetWorldContext->World()->GetNetMode() != NM_Client || WorldContext.PIEInstance < TargetWorldContext->PIEInstance)))
			{
				TargetWorldContext = &WorldContext;
			}

			if (World->GetNetMode() == NM_Standalone)
			{
				break;
			}
		}
	}

	if (TargetWorldContext)
	{
		TargetWorldIndex = TargetWorldContext->PIEInstance;
	}
}

FText SUMGOutlinerWidgets::GetWorldDescription(const FWorldContext& WorldContext)
{
	UWorld* World = WorldContext.World();
	if (!World)
	{
		return FText::GetEmpty();
	}

	FText Postfix;
	switch (World->GetNetMode())
	{
	case NM_Client:
		Postfix = FText::Format(LOCTEXT("ClientPostfixFormat", "(Client {0})"), FText::AsNumber(WorldContext.PIEInstance - 1));
		break;
	case NM_DedicatedServer:
	case NM_ListenServer:
		Postfix = LOCTEXT("ServerPostfix", "(Server)");
		break;
	case NM_Standalone:
		Postfix = LOCTEXT("PlayInEditorPostfix", "(Play In Editor)");
		break;
	default:
		break;
	}

	return FText::Format(
		LOCTEXT("WorldFormat", "{0} {1}"),
		FText::FromString(World->GetFName().GetPlainNameString()),
		Postfix
	);
}

#pragma endregion SettingsMenu

#pragma region Statistics

FReply SUMGOutlinerWidgets::OnStatisticsButtonClick()
{
	Settings.bExpandStatistics = !Settings.bExpandStatistics;
	Settings.SaveConfig();
	return FReply::Handled();
}

const FSlateBrush* SUMGOutlinerWidgets::GetStatisticsButtonImage() const
{
	return FAppStyle::GetBrush(Settings.bExpandStatistics ? "Symbols.DownArrow" : "Symbols.UpArrow");
}

EVisibility SUMGOutlinerWidgets::GetTotalStatisticsVisibility() const
{
	return Settings.bExpandStatistics ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;
}

FText SUMGOutlinerWidgets::GetTotalStatisticsText() const
{
	if (Settings.bEnableTotalVisibilityStatistics)
	{
		FWidgetStatistics VisibilityStatistics;
		uint64 VisibleChildrenNum = 0;
		for (const auto ItemData : WidgetsTreeViewRoots)
		{
			ItemData->GetWidgetStatistics(VisibilityStatistics, true);
			if (ItemData.IsValid() && ItemData->IsWidgetVisible())
			{
				VisibleChildrenNum++;
			}
		}
		return FText::FromString(
			FString::Format(
				TEXT("RootWidget: {0}({4})     /     Widget: {1}({5})     /     UserWidget: {2}({6})     /     CanvasPanel: {3}({7})"),
				{
					WidgetStatistics.RootWidgetNum, WidgetStatistics.WidgetNum, WidgetStatistics.UserWidgetNum, WidgetStatistics.CanvasPanelNum,
					VisibleChildrenNum, VisibilityStatistics.WidgetNum, VisibilityStatistics.UserWidgetNum, VisibilityStatistics.CanvasPanelNum
				}
			)
		);
	}
	else
	{
		return FText::FromString(
			FString::Format(
				TEXT("RootWidget: {0}     /     Widget: {1}     /     UserWidget: {2}     /     CanvasPanel: {3}"),
				{
					WidgetStatistics.RootWidgetNum, WidgetStatistics.WidgetNum, WidgetStatistics.UserWidgetNum, WidgetStatistics.CanvasPanelNum
				}
			)
		);
	}
};

EVisibility SUMGOutlinerWidgets::GetSelectedStatisticsVisibility() const
{
	return (Settings.bExpandStatistics && SelectedItemData.IsValid() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed);
}

FText SUMGOutlinerWidgets::GetSelectedStatisticsText() const
{
	if (!SelectedItemData.IsValid())
	{
		return FText::GetEmpty();
	}

	const TSharedPtr<FUMGOutlinerWidgetsTreeItem> ItemData = SelectedItemData.Pin();

	FWidgetStatistics Statistics;
	ItemData->GetWidgetStatistics(Statistics);

	if (Settings.bEnableSelectedVisibilityStatistics)
	{
		FWidgetStatistics VisibilityStatistics;
		ItemData->GetWidgetStatistics(VisibilityStatistics, true);
		return FText::FromString(
			FString::Format(
				TEXT("ChildWidget: {0}({4})     /     Widget: {1}({5})     /     UserWidget: {2}({6})     /     CanvasPanel: {3}({7})"),
				{
					ItemData->GetChildrenNum(), Statistics.WidgetNum, Statistics.UserWidgetNum, Statistics.CanvasPanelNum,
					ItemData->GetVisibleChildrenNum(), VisibilityStatistics.WidgetNum, VisibilityStatistics.UserWidgetNum, VisibilityStatistics.CanvasPanelNum
				}
			)
		);
	}
	else
	{
		return FText::FromString(
			FString::Format(
				TEXT("ChildWidget: {0}     /     Widget: {1}     /     UserWidget: {2}     /     CanvasPanel: {3}"),
				{
					ItemData->GetChildrenNum(), Statistics.WidgetNum, Statistics.UserWidgetNum, Statistics.CanvasPanelNum
				}
			)
		);
	}
}

#pragma endregion Statistics

#pragma region Widgets

void SUMGOutlinerWidgets::SetSelection(const TWeakObjectPtr<UWidget> InWidget)
{
	// 无效控件
	if (!InWidget.IsValid())
	{
		return;
	}

	// 避免重复触发选中
	if (SelectedWidgetSet.Contains(InWidget))
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[UMGOutliner][SUMGOutlinerWidgets] SetSelection() > Widget: \"%s\""),
	       InWidget.IsValid() ? *InWidget->GetName(): TEXT("<None>")
	)

	// 记录选中
	SelectedWidgetSet.Reset();
	SelectedWidgetSet.Add(InWidget);

	// 刷新控件树
	Refresh();

	// 滚动到选中项
	ScrollToSelection();
}

void SUMGOutlinerWidgets::ClearSelection() const
{
	UE_LOG(LogTemp, Log, TEXT("[UMGOutliner][SUMGOutlinerWidgets] ClearSelection()"))

	WidgetsTreeViewPtr->ClearSelection();
}

void SUMGOutlinerWidgets::ScrollToSelection() const
{
	for (const TWeakPtr<FUMGOutlinerWidgetsTreeItem>& WeakItemData : SelectedItemDataArray)
	{
		if (const TSharedPtr<FUMGOutlinerWidgetsTreeItem> ItemData = WeakItemData.Pin())
		{
			WidgetsTreeViewPtr->RequestScrollIntoView(ItemData);
			break;
		}
	}
}

void SUMGOutlinerWidgets::Clear()
{
	UE_LOG(LogTemp, Log, TEXT("[UMGOutliner][SUMGOutlinerWidgets] Clear()"))

	// 重置树视图状态记录
	SelectedWidgetSet.Reset();
	SelectedItemDataArray.Reset();
	ExpandedWidgetSet.Reset();
	ExpandedItemDataArray.Reset();

	// 重置统计数据
	WidgetStatistics.Reset();

	// 重置控件数据
	WidgetsTreeViewRoots.Reset();
	WidgetsRoots.Reset();

	// 重置刷新耗时
	RefreshTime = 0.0f;

	// 刷新树视图
	WidgetsFilterHandlerPtr->RefreshAndFilterTree();
	// WidgetsTreeViewPtr->RequestTreeRefresh();

	// 重置详情和动画面板
	SetWidgetDetails(nullptr);
	SetWidgetAnimations(nullptr);
}

void SUMGOutlinerWidgets::Refresh()
{
	const uint32 BeginCycles = FPlatformTime::Cycles();
	ChooseTargetWorld();

	// 记录滚动位置
	const float ScrollOffset = WidgetsTreeViewPtr->GetScrollOffset();

	// 重置控件数据
	WidgetsTreeViewRoots.Reset();
	WidgetsRoots.Reset();
	// 重置树视图状态记录
	ExpandedItemDataArray.Reset();
	SelectedItemDataArray.Reset();
	// 重置统计数据
	WidgetStatistics.Reset();

	// 获取UI控件
	FetchRootUserWidgets();
	// 获取WidgetComponent控件
	if (Settings.bIncludeWidgetsFromWidgetComponents)
	{
		FetchRootUserWidgetsFromWidgetComponents();
	}

	// 刷新树视图
	WidgetsFilterHandlerPtr->RefreshAndFilterTree();
	// WidgetsTreeViewPtr->RequestTreeRefresh();

	// 恢复展开状态
	for (const TWeakPtr<FUMGOutlinerWidgetsTreeItem>& WeakItemData : ExpandedItemDataArray)
	{
		if (const TSharedPtr<FUMGOutlinerWidgetsTreeItem> ItemData = WeakItemData.Pin())
		{
			WidgetsTreeViewPtr->SetItemExpansion(ItemData, true);
		}
	}
	ExpandedItemDataArray.Reset();

	// 恢复选中状态
	for (const TWeakPtr<FUMGOutlinerWidgetsTreeItem>& WeakItemData : SelectedItemDataArray)
	{
		if (const TSharedPtr<FUMGOutlinerWidgetsTreeItem> ItemData = WeakItemData.Pin())
		{
			WidgetsTreeViewPtr->SetSelection(ItemData, ESelectInfo::Type::Direct);
			break;
		}
	}

	// 恢复滚动位置
	WidgetsTreeViewPtr->SetScrollOffset(ScrollOffset);

	// 输出刷新耗时
	const uint32 EndCycles = FPlatformTime::Cycles();
	RefreshTime = FPlatformTime::ToMilliseconds(EndCycles - BeginCycles);
	UE_LOG(LogTemp, Log, TEXT("[UMGOutliner][SUMGOutlinerWidgets] Refresh() > CostTime: %fms"), RefreshTime);
}

void SUMGOutlinerWidgets::SetTargetWorldIndex(const int32 InWorldIndex)
{
	if (InWorldIndex == TargetWorldIndex)
	{
		return;
	}

	TargetWorldIndex = InWorldIndex;

	if (CheckGameWorld(TargetWorldIndex))
	{
		Refresh();
	}
}

void SUMGOutlinerWidgets::FetchRootUserWidgets()
{
	TArray<UUserWidget*> UserWidgets;
	GetRootUserWidgets(UserWidgets);
	if (!UserWidgets.IsEmpty())
	{
		for (int32 i = 0; i < UserWidgets.Num(); ++i)
		{
			UUserWidget* UserWidget = UserWidgets[i];
			if (UserWidget && UserWidget->GetRootWidget())
			{
				TSharedPtr<FUMGOutlinerWidgetsTreeItem> ItemData = MakeShareable(new FUMGOutlinerWidgetsTreeItem());
				ItemData->Init(
					nullptr,
					UserWidget, nullptr,
					ExpandedWidgetSet, ExpandedItemDataArray,
					SelectedWidgetSet, SelectedItemDataArray,
					WidgetStatistics
				);
				// 填充额外信息
				{
					// ...
				}
				WidgetsTreeViewRoots.Add(ItemData);
				WidgetsRoots.Add(UserWidget);
			}
		}
	}
}

void SUMGOutlinerWidgets::FetchRootUserWidgetsFromWidgetComponents()
{
	// 列出已注册到UMGOutlinerSubsystem的WidgetComponent
	if (const UUMGOutlinerSubsystem* UMGOutlinerSubsystem = GetUMGOutlinerSubsystem(TargetWorldIndex))
	{
		for (TWeakObjectPtr<UWidgetComponent> WidgetComponentPtr : UMGOutlinerSubsystem->GetRegisteredWidgetComponents())
		{
			if (!WidgetComponentPtr.IsValid())
			{
				continue;
			}
			UWidgetComponent* WidgetComponent = WidgetComponentPtr.Get();
			if (UUserWidget* UserWidget = WidgetComponent->GetWidget())
			{
				TSharedPtr<FUMGOutlinerWidgetsTreeItem> ItemData = MakeShareable(new FUMGOutlinerWidgetsTreeItem());
				ItemData->Init(
					nullptr,
					UserWidget, WidgetComponent,
					ExpandedWidgetSet, ExpandedItemDataArray,
					SelectedWidgetSet, SelectedItemDataArray,
					WidgetStatistics
				);
				// 填充额外信息
				{
					// 控件渲染空间
					if (WidgetComponent->GetWidgetSpace() == EWidgetSpace::World)
					{
						ItemData->CustomTags.Add(TEXT("World"));
					}
					else
					{
						ItemData->CustomTags.Add(TEXT("Screen"));
					}
					// Actor名称
					if (const AActor* Actor = WidgetComponent->GetOwner())
					{
						ItemData->CustomTags.Add(Actor->GetActorLabel());
					}
				}
				WidgetsTreeViewRoots.Add(ItemData);
				WidgetsRoots.Add(UserWidget);
			}
		}
	}
}

void SUMGOutlinerWidgets::GetRootUserWidgets(OUT TArray<UUserWidget*>& OutUserWidgets) const
{
	// 获取世界实例
	UWorld* World = FUMGOutlinerUtils::GetGameWorld(TargetWorldIndex);
	if (World == nullptr)
	{
		return;
	}

	// 获取项目自定义的根控件
	TArray<TSharedPtr<SWidget>> RootWidgets;
	if (const UUMGOutlinerSubsystem* UMGOutlinerSubsystem = UUMGOutlinerSubsystem::Get(World))
	{
		RootWidgets = UMGOutlinerSubsystem->GetRootWidgets();
	}

	if (!RootWidgets.IsEmpty())
	{
		// 同时登记父容器和子容器时，从父容器统一展开
		TArray<SWidget*> PendingWidgets;
		for (int32 RootIndex = RootWidgets.Num() - 1; RootIndex >= 0; --RootIndex)
		{
			const TSharedPtr<SWidget>& RootWidget = RootWidgets[RootIndex];
			TSharedPtr<SWidget> ParentWidget = RootWidget->GetParentWidget();
			while (ParentWidget.IsValid() && !RootWidgets.Contains(ParentWidget))
			{
				ParentWidget = ParentWidget->GetParentWidget();
			}
			if (!ParentWidget.IsValid())
			{
				PendingWidgets.Add(RootWidget.Get());
			}
		}

		// 找到最外层 UMG 控件后，由 UMG 控件树负责展开其子级
		while (!PendingWidgets.IsEmpty())
		{
			SWidget* Widget = PendingWidgets.Pop(EAllowShrinking::No);
			UUserWidget* UserWidget = FUMGOutlinerUtils::GetSourceUserWidget(Widget);
			if ((UserWidget && UserWidget->GetWorld() == World) && UserWidget->GetRootWidget())
			{
				OutUserWidgets.AddUnique(UserWidget);
			}
			else
			{
				// 与 Widget Reflector 一样读取缓存容器中的子控件
#if WITH_SLATE_DEBUGGING
				FChildren* Children = Widget->Debug_GetChildrenForReflector();
#else
				FChildren* Children = Widget->GetChildren();
#endif
				// 逆序入栈，使树中的节点顺序与 Slate 容器一致
				for (int32 ChildIndex = Children->Num() - 1; ChildIndex >= 0; --ChildIndex)
				{
					PendingWidgets.Add(&Children->GetChildAt(ChildIndex).Get());
				}
			}
		}
	}
	else
	{
		// 默认从视口收集顶层 UMG 控件
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, OutUserWidgets, UUserWidget::StaticClass(), true);
	}
}

void SUMGOutlinerWidgets::OnWidgetSelectionChanged(const TWeakObjectPtr<UWidget> InWidget)
{
	// 目前仅支持选中一个控件
	SelectedWidgetSet.Reset();
	if (InWidget.IsValid())
	{
		SelectedWidgetSet.Add(InWidget);
	}

	// 更新子窗口
	SetWidgetVisualization(InWidget);
	SetWidgetDetails(InWidget);
	SetWidgetAnimations(InWidget);
}

#pragma endregion Widgets

#pragma region WidgetDetails

void SUMGOutlinerWidgets::SetWidgetDetails(const TWeakObjectPtr<UWidget> InWidget) const
{
	if (SUMGOutlinerDetails* DetailsView = GetUMGOutlinerDetails())
	{
		// 绑定修改控件属性的委托
		if (!DetailsView->OnFinishedChangingProperties.IsBoundToObject(this))
		{
			DetailsView->OnFinishedChangingProperties.AddRaw(this, &SUMGOutlinerWidgets::OnWidgetDetailsFinishedChangingProperties);
		}
		// 设置目标控件
		DetailsView->SetWidget(InWidget);
	}
}

void SUMGOutlinerWidgets::OnWidgetDetailsFinishedChangingProperties(const TObjectPtr<UWidget> InWidget, const FPropertyChangedEvent& InPropertyChangedEvent) const
{
	// 对于WidgetComponent控件需要主动请求渲染更新，否则属性修改可能不会生效（表现上）
	if (const TSharedPtr<FUMGOutlinerWidgetsTreeItem> ItemData = SelectedItemData.Pin())
	{
		if (ItemData.IsValid() && ItemData->WidgetComponent.IsValid())
		{
			ItemData->WidgetComponent->RequestRenderUpdate();
		}
	}
}

#pragma endregion WidgetDetails

#pragma region WidgetAnimations

void SUMGOutlinerWidgets::SetWidgetAnimations(const TWeakObjectPtr<UWidget> InWidget) const
{
	if (SUMGOutlinerAnimations* AnimationsView = GetUMGOutlinerAnimations())
	{
		if (InWidget.IsValid())
		{
			if (UUserWidget* UserWidget = Cast<UUserWidget>(InWidget))
			{
				AnimationsView->SetUserWidget(UserWidget);
			}
			else
			{
				// AnimationsView->SetUserWidget(InWidget->GetTypedOuter<UUserWidget>());
				AnimationsView->SetUserWidget(FUMGOutlinerUtils::GetParentUserWidget(InWidget.Get()));
			}
		}
		else
		{
			AnimationsView->SetUserWidget(nullptr);
		}
	}
}

#pragma endregion WidgetAnimations

#pragma region WidgetVisualization

void SUMGOutlinerWidgets::SetWidgetVisualization(const TWeakObjectPtr<UWidget> InWidget) const
{
	if (UUMGOutlinerSubsystem* UMGOutlinerSubsystem = GetUMGOutlinerSubsystem(TargetWorldIndex))
	{
		if (InWidget.IsValid() && Settings.bEnableWidgetVisualization)
		{
			if (Settings.bEnableWidgetPathVisualization)
			{
				TArray<TWeakObjectPtr<UWidget>> Widgets = {InWidget};
				TSharedPtr<SWidget> Current = InWidget.Get()->TakeWidget()->GetParentWidget();
				while (Current.IsValid())
				{
					if (UWidget* Widget = FUMGOutlinerUtils::GetSourceWidget(Current.Get()))
					{
						Widgets.Add(Widget);
					}
					Current = Current->GetParentWidget();
				}
				UMGOutlinerSubsystem->SetWidgetsVisualization(Widgets);
			}
			else
			{
				UMGOutlinerSubsystem->SetWidgetsVisualization({InWidget});
			}
		}
		else
		{
			UMGOutlinerSubsystem->SetWidgetsVisualization({});
		}
	}
}

void SUMGOutlinerWidgets::RefreshWidgetVisualization() const
{
	if (Settings.bEnableWidgetVisualization && !SelectedWidgetSet.IsEmpty())
	{
		SetWidgetVisualization(*SelectedWidgetSet.begin());
	}
	else
	{
		SetWidgetVisualization(nullptr);
	}
}

#pragma endregion WidgetVisualization

#pragma region 工具函数

bool SUMGOutlinerWidgets::CheckGameWorld(const int32 InWorldIndex)
{
	if (FUMGOutlinerUtils::GetGameWorld(InWorldIndex) == nullptr)
	{
		FUMGOutlinerUtils::AddNotification(
			FText::Format(LOCTEXT("TheGameWorldDoesNotExist", "The game world {0} does not exist."), {InWorldIndex})
		);
		return false;
	}
	return true;
}

UUMGOutlinerSubsystem* SUMGOutlinerWidgets::GetUMGOutlinerSubsystem(const int32 InWorldIndex)
{
	if (const UWorld* World = FUMGOutlinerUtils::GetGameWorld(InWorldIndex))
	{
		return UUMGOutlinerSubsystem::Get(World);
	}
	return nullptr;
}

SUMGOutlinerDetails* SUMGOutlinerWidgets::GetUMGOutlinerDetails()
{
	FUMGOutlinerEditorModule& EditorModule = FModuleManager::LoadModuleChecked<FUMGOutlinerEditorModule>(
		UMGOutlinerEditorModuleName
	);
	const TSharedPtr<SUMGOutlinerDetails>& DetailsViewPtr = EditorModule.GetDetailsView().Pin();
	return DetailsViewPtr.Get();
}

SUMGOutlinerAnimations* SUMGOutlinerWidgets::GetUMGOutlinerAnimations()
{
	FUMGOutlinerEditorModule& EditorModule = FModuleManager::LoadModuleChecked<FUMGOutlinerEditorModule>(
		UMGOutlinerEditorModuleName
	);
	const TSharedPtr<SUMGOutlinerAnimations>& AnimationsViewPtr = EditorModule.GetAnimationsView().Pin();
	return AnimationsViewPtr.Get();
}

#pragma endregion 工具函数

#undef LOCTEXT_NAMESPACE
