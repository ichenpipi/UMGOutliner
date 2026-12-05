// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#include "UMGOutlinerDetails.h"

#include "Editor.h"
#include "Editor/Transactor.h"
#include "EditorClassUtils.h"
#include "Engine/GameViewportClient.h"
#include "IDetailsView.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "UMGOutlinerDetailsPropertyRow.h"
#include "Components/PanelWidget.h"
#include "Components/Widget.h"
#include "Misc/UMGOutlinerUtils.h"
#include "Styling/AppStyle.h"
#include "Styling/SlateIconFinder.h"
#include "Widgets/SViewport.h"
#include "Widgets/WidgetConstants.h"
#include "Widgets/Layout/SScrollBorder.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "UMGOutlinerEditorModule"

void SUMGOutlinerDetails::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SOverlay)

		// Content
		+ SOverlay::Slot()
		[
			SNew(SBox)
			.Visibility(this, &SUMGOutlinerDetails::GetContentVisibility)
			[
				SNew(SVerticalBox)

				// Name
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(6.0f)
				[
					SNew(SHorizontalBox)

					// WidgetClassIcon
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.Padding(0.0f, 0.0f, 6.0f, 0.0f)
					.VAlign(VAlign_Center)
					[
						SNew(SImage)
						.Image(this, &SUMGOutlinerDetails::GetWidgetClassIcon)
						.ToolTipText(this, &SUMGOutlinerDetails::GetWidgetClassIconTooltipText)
						.ColorAndOpacity(FSlateColor::UseForeground())
					]

					// WidgetName
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.Padding(0.0f, 0.0f, 6.0f, 0.0f)
					[
						SNew(SBox)
						.WidthOverride(300.0f)
						.VAlign(VAlign_Center)
						[
							SNew(SEditableTextBox)
							.SelectAllTextWhenFocused(true)
							.HintText(LOCTEXT("Name", "Name"))
							.Text(this, &SUMGOutlinerDetails::GetWidgetNameText)
							.IsReadOnly(true)
						]
					]

					// IsVariable
					+ SHorizontalBox::Slot()
					.AutoWidth()
					[
						SNew(SCheckBox)
						.Visibility(this, &SUMGOutlinerDetails::GetWidgetVariableVisibility)
						.IsChecked(this, &SUMGOutlinerDetails::GetWidgetVariableCheckBoxState)
						.IsEnabled(false)
						.Padding(FMargin(3.0f, 1.0f, 18.0f, 1.0f))
						[
							SNew(STextBlock)
							.Text(LOCTEXT("IsVariable", "Is Variable"))
						]
					]

					// ClassLink
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					[
						SAssignNew(ClassLinkArea, SBox)
					]
				]

				+ SVerticalBox::Slot()
				.FillHeight(1.0f)
				[
					SAssignNew(ContentSplitter, SSplitter)
					.MinimumSlotHeight(80.0f)
					.Orientation(Orient_Vertical)
					.Style(FAppStyle::Get(), "SplitterDark")
					.PhysicalSplitterHandleSize(2.0f)

					// Transform
					+ SSplitter::Slot()
					.Value(this, &SUMGOutlinerDetails::GetTransformRowSizePercent)
					.OnSlotResized(this, &SUMGOutlinerDetails::OnTransformRowResized)
					[
						SAssignNew(TransformView, SBorder)
						.BorderImage(FAppStyle::Get().GetBrush("WhiteBrush"))
						.BorderBackgroundColor(WidgetConstants::GetRowBackgroundColor(1, false))
						.Padding(0.0f, 0.0f, 0.0f, 1.0f)
						[
							SNew(SVerticalBox)

							// 标题
							+ SVerticalBox::Slot()
							.AutoHeight()
							[
								SAssignNew(TransformTitleView, SBorder)
								.BorderImage(FAppStyle::Get().GetBrush("WhiteBrush"))
								.BorderBackgroundColor(WidgetConstants::GetRowBackgroundColor(1, false))
								.Padding(2.0f, 0.0f, 2.0f, 0.0f)
								[
									SNew(SBox)
									.VAlign(VAlign_Center)
									.HAlign(HAlign_Fill)
									.HeightOverride(24.0f)
									[
										SNew(SButton)
										.ButtonStyle(FCoreStyle::Get(), "NoBorder")
										.HAlign(HAlign_Fill)
										.VAlign(VAlign_Center)
										.ClickMethod(EButtonClickMethod::MouseDown)
										.OnClicked(this, &SUMGOutlinerDetails::OnTransformExpanderClicked)
										.ContentPadding(0.0f)
										.IsFocusable(false)
										[
											SNew(SHorizontalBox)

											// 箭头
											+ SHorizontalBox::Slot()
											.AutoWidth()
											[
												SNew(SBox)
												.HAlign(HAlign_Left)
												.VAlign(VAlign_Center)
												.HeightOverride(16.0f)
												.WidthOverride(16.0f)
												[
													SNew(SButton)
													.ButtonStyle(FCoreStyle::Get(), "NoBorder")
													.VAlign(VAlign_Center)
													.HAlign(HAlign_Center)
													.ClickMethod(EButtonClickMethod::MouseDown)
													.OnClicked(this, &SUMGOutlinerDetails::OnTransformExpanderClicked)
													.ContentPadding(0.0f)
													.IsFocusable(false)
													[
														SNew(SImage)
														.Image(this, &SUMGOutlinerDetails::GetTransformExpanderImage)
														.ColorAndOpacity(FSlateColor::UseSubduedForeground())
													]
												]
											]

											// 文本
											+ SHorizontalBox::Slot()
											[
												SNew(SBox)
												.HAlign(HAlign_Left)
												.VAlign(VAlign_Center)
												.Padding(4.0f, 0.0f, 0.0f, 0.0f)
												[
													SNew(STextBlock)
													.Text(LOCTEXT("Transform", "Transform"))
													.Font(FAppStyle::GetFontStyle(WidgetConstants::CategoryFontStyle))
													.TextStyle(FAppStyle::Get(), "DetailsView.CategoryTextStyle")
												]
											]
										]
									]
								]
							]

							// 列表
							+ SVerticalBox::Slot()
							.Padding(2.0f, 0.0f)
							[
								SNew(SBorder)
								.BorderImage(FAppStyle::Get().GetBrush("DetailsView.GridLine"))
								.Padding(FMargin(0.0f, 1.0f, 0.0f, 0.0f))
								[
									SNew(SScrollBorder, GetTransformListView().ToSharedRef())
									[
										GetTransformListView().ToSharedRef()
									]
								]
							]
						]
					]

					// Details
					+ SSplitter::Slot()
					.Value(this, &SUMGOutlinerDetails::GetDetailsRowSizePercent)
					.OnSlotResized(this, &SUMGOutlinerDetails::OnDetailsRowResized)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot()
						.AutoHeight()
						[
							GetDetailsView()->GetFilterAreaWidget().ToSharedRef()
						]
						+ SVerticalBox::Slot()
						[
							GetDetailsView().ToSharedRef()
						]
					]
				]
			]
		]

		// NoWidgetTextBlock
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.Visibility(this, &SUMGOutlinerDetails::GetPlaceholderVisibility)
			[
				SNew(STextBlock)
				.TextStyle(FAppStyle::Get(), "UMGEditor.NoAnimationFont")
				.Text(LOCTEXT("NoWidgetSelected", "No Widget Selected"))
			]
		]
	];
}

EVisibility SUMGOutlinerDetails::GetContentVisibility() const
{
	return Widget.IsValid() ? EVisibility::Visible : EVisibility::Collapsed;
}

EVisibility SUMGOutlinerDetails::GetPlaceholderVisibility() const
{
	return Widget.IsValid() ? EVisibility::Collapsed : EVisibility::Visible;
}

#pragma region Name

const FSlateBrush* SUMGOutlinerDetails::GetWidgetClassIcon() const
{
	if (!Widget.IsValid())
	{
		return nullptr;
	}
	const FSlateIcon WidgetIcon = FSlateIconFinder::FindIconForClass(Widget->GetClass());
	return WidgetIcon.GetIcon();
}

FText SUMGOutlinerDetails::GetWidgetClassIconTooltipText() const
{
	if (!Widget.IsValid())
	{
		return FText::GetEmpty();
	}
	return FText::FromString(Widget->GetClass()->GetName());
}

FText SUMGOutlinerDetails::GetWidgetNameText() const
{
	if (!Widget.IsValid())
	{
		return FText::GetEmpty();
	}
	return FText::FromString(Widget->GetName());
}

EVisibility SUMGOutlinerDetails::GetWidgetVariableVisibility() const
{
	return bIsDynamicUserWidget ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible;
}

ECheckBoxState SUMGOutlinerDetails::GetWidgetVariableCheckBoxState() const
{
	if (!Widget.IsValid())
	{
		return ECheckBoxState::Undetermined;
	}
	return Widget->bIsVariable ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
}

#pragma endregion Name

#pragma region Transform

const FSlateBrush* SUMGOutlinerDetails::GetTransformExpanderImage() const
{
	const float TransformTitleLocalSize = TransformTitleView->GetCachedGeometry().GetLocalSize().Y;
	const float TransformLocalSize = TransformView->GetCachedGeometry().GetLocalSize().Y;
	const bool bIsExpanded = TransformLocalSize >= TransformTitleLocalSize + 1.0f;
	if (bIsExpanded)
	{
		return FAppStyle::Get().GetBrush("TreeArrow_Expanded");
	}
	return FAppStyle::Get().GetBrush("TreeArrow_Collapsed");
}

FReply SUMGOutlinerDetails::OnTransformExpanderClicked()
{
	const float AvailableSize = ContentSplitter->GetCachedGeometry().GetLocalSize().Y;
	if (AvailableSize <= 0.0f)
	{
		return FReply::Handled();
	}

	const float TransformTitleLocalSize = TransformTitleView->GetCachedGeometry().GetLocalSize().Y;
	const float TransformLocalSize = TransformView->GetCachedGeometry().GetLocalSize().Y;
	const bool bIsExpanded = (TransformLocalSize >= TransformTitleLocalSize + 1.0f);
	if (bIsExpanded)
	{
		// 折叠
		CachedTransformRowSizePercent = (TransformTitleLocalSize + 1.0f) / AvailableSize;
	}
	else
	{
		// 展开
		CachedTransformRowSizePercent = (TransformView->GetDesiredSize().Y + 1.0f) / AvailableSize;
	}

	return FReply::Handled();
}

float SUMGOutlinerDetails::GetTransformRowSizePercent() const
{
	const float AvailableSize = ContentSplitter->GetCachedGeometry().GetLocalSize().Y;
	if (AvailableSize <= 0.0f)
	{
		return 0.0f;
	}

	if (CachedTransformRowSizePercent < 0.0f)
	{
		constexpr float TransformRowInitialSize = 100.0f;
		CachedTransformRowSizePercent = TransformRowInitialSize / AvailableSize;
	}
	return CachedTransformRowSizePercent;
}

void SUMGOutlinerDetails::OnTransformRowResized(const float InFillPercent)
{
	const float AvailableSize = ContentSplitter->GetCachedGeometry().GetLocalSize().Y;
	if (AvailableSize <= 0.0f)
	{
		return;
	}

	const float MinTransformSize = (TransformTitleView->GetDesiredSize().Y + 1.0f) / AvailableSize;
	const float MaxTransformSize = (TransformView->GetDesiredSize().Y + 1.0f) / AvailableSize;
	CachedTransformRowSizePercent = FMath::Clamp(InFillPercent, MinTransformSize, MaxTransformSize);
}

float SUMGOutlinerDetails::GetDetailsRowSizePercent() const
{
	return 1.0f - CachedTransformRowSizePercent;
}

void SUMGOutlinerDetails::OnDetailsRowResized(const float InFillPercent)
{
}

TSharedPtr<SUMGOutlinerDetailsPropertyListView> SUMGOutlinerDetails::GetTransformListView()
{
	if (!TransformListView.IsValid())
	{
		SAssignNew(TransformListView, SUMGOutlinerDetailsPropertyListView)
		.SelectionMode(ESelectionMode::None)
		.OnGenerateRow(this, &SUMGOutlinerDetails::OnTransformListViewGenerateRow)
		.ListItemsSource(&TransformListItemsSource);

		// 填充属性
		TransformListItemsSource.Add(MakeShareable(new FUMGOutlinerDetailsPropertyItem(
			TEXT("DesiredSize"),
			TEXT("The widget's desired size."),
			FUMGOutlinerDetailsPropertyItem::EPropertyType::Vector2d,
			FUMGOutlinerDetailsPropertyItem::FPropertyValue{.Vector2d = TFunction<FVector2d()>([&]() { return GetWidgetDesiredSize(); })}
		)));
		TransformListItemsSource.Add(MakeShareable(new FUMGOutlinerDetailsPropertyItem(
			TEXT("LocalSize"),
			TEXT("The size of the geometry in local space."),
			FUMGOutlinerDetailsPropertyItem::EPropertyType::Vector2f,
			FUMGOutlinerDetailsPropertyItem::FPropertyValue{.Vector2f = TFunction<FVector2f()>([&]() { return GetWidgetLocalSize(); })}
		)));

		TransformListItemsSource.Add(MakeShareable(new FUMGOutlinerDetailsPropertyItem(
			TEXT("LocalPosition"),
			TEXT("The local position in render space."),
			FUMGOutlinerDetailsPropertyItem::EPropertyType::Vector2f,
			FUMGOutlinerDetailsPropertyItem::FPropertyValue{.Vector2f = TFunction<FVector2f()>([&]() { return GetWidgetLocalPosition(); })}
		)));
		TransformListItemsSource.Add(MakeShareable(new FUMGOutlinerDetailsPropertyItem(
			TEXT("ViewportPosition"),
			TEXT("The absolute position (based on viewport) in render space."),
			FUMGOutlinerDetailsPropertyItem::EPropertyType::Vector2f,
			FUMGOutlinerDetailsPropertyItem::FPropertyValue{.Vector2f = TFunction<FVector2f()>([&]() { return GetWidgetViewportPosition(); })}
		)));
		TransformListItemsSource.Add(MakeShareable(new FUMGOutlinerDetailsPropertyItem(
			TEXT("ScreenPosition"),
			TEXT("The absolute position in render space."),
			FUMGOutlinerDetailsPropertyItem::EPropertyType::Vector2f,
			FUMGOutlinerDetailsPropertyItem::FPropertyValue{.Vector2f = TFunction<FVector2f()>([&]() { return GetWidgetScreenPosition(); })}
		)));

		TransformListItemsSource.Add(MakeShareable(new FUMGOutlinerDetailsPropertyItem(
			TEXT("Scale"),
			TEXT("Scale in absolute space. Equivalent to the scale of the accumulated layout transform."),
			FUMGOutlinerDetailsPropertyItem::EPropertyType::Float,
			FUMGOutlinerDetailsPropertyItem::FPropertyValue{.Float = TFunction<float()>([&]() { return GetWidgetGeometryScale(); })}
		)));

		// TransformTreeItemsSource.Add(MakeShareable(new FUMGOutlinerDetailsPropertyItem(
		// 	TEXT("RenderTransformPivot"),
		// 	TEXT("The render transform pivot controls the location about which transforms are applied. This value is a normalized coordinate about which things like rotations will occur."),
		// 	FUMGOutlinerDetailsPropertyItem::EPropertyType::Vector2d,
		// 	FUMGOutlinerDetailsPropertyItem::FPropertyValue{.Vector2d = TFunction<FVector2d()>([&]() { return GetWidgetRenderTransformPivot(); })}
		// )));
		// TransformTreeItemsSource.Add(MakeShareable(new FUMGOutlinerDetailsPropertyItem(
		// 	TEXT("RenderTransformScale"),
		// 	TEXT("The scale to apply to the widget."),
		// 	FUMGOutlinerDetailsPropertyItem::EPropertyType::Vector2d,
		// 	FUMGOutlinerDetailsPropertyItem::FPropertyValue{.Vector2d = TFunction<FVector2d()>([&]() { return GetWidgetRenderTransformScale(); })}
		// )));

		TransformListItemsSource.Add(MakeShareable(new FUMGOutlinerDetailsPropertyItem(
			TEXT("Geometry (TickSpace)"),
			TEXT("Gets the last geometry used to Tick the widget. This data may not exist yet if this call happens prior to the widget having been ticked/painted, or it may be out of date, or a frame behind."),
			FUMGOutlinerDetailsPropertyItem::EPropertyType::String,
			FUMGOutlinerDetailsPropertyItem::FPropertyValue{.String = TFunction<FString()>([&]() { return GetWidgetTickSpaceGeometryString(); })}
		)));
		// TransformTreeItemsSource.Add(MakeShareable(new FUMGOutlinerDetailsPropertyItem(
		// 	TEXT("Geometry (PaintSpace)"),
		// 	TEXT("Gets the last geometry used to Tick the widget. This data may not exist yet if this call happens prior to the widget having been ticked/painted, or it may be out of date, or a frame behind."),
		// 	FUMGOutlinerDetailsPropertyItem::EPropertyType::String,
		// 	FUMGOutlinerDetailsPropertyItem::FPropertyValue{.String = TFunction<FString()>([&]() { return GetWidgetPaintSpaceGeometryString(); })}
		// )));
	}

	return TransformListView;
}

TSharedRef<ITableRow> SUMGOutlinerDetails::OnTransformListViewGenerateRow(TSharedPtr<FUMGOutlinerDetailsPropertyItem> InItemData, const TSharedRef<STableViewBase>& InOwnerTableView)
{
	return SNew(SUMGOutlinerDetailsPropertyRow, InItemData, InOwnerTableView);
}

FVector2d SUMGOutlinerDetails::GetWidgetDesiredSize() const
{
	if (Widget.IsValid())
	{
		return Widget->GetDesiredSize();
	}
	return FVector2d::ZeroVector;
}

FVector2f SUMGOutlinerDetails::GetWidgetLocalSize() const
{
	if (Widget.IsValid())
	{
		const FGeometry& Geometry = Widget->GetTickSpaceGeometry();
		return Geometry.GetLocalSize() * Geometry.Scale;
	}
	return FVector2f::ZeroVector;
}

FVector2f SUMGOutlinerDetails::GetWidgetLocalPosition() const
{
	if (Widget.IsValid())
	{
		if (const UPanelWidget* ParentWidget = Widget->GetParent())
		{
			const FGeometry& Geometry = Widget->GetTickSpaceGeometry();
			const FVector2f AbsolutePosition = Geometry.GetAbsolutePosition();

			const FGeometry& ParentGeometry = ParentWidget->GetTickSpaceGeometry();
			const FVector2f LocalPosition = ParentGeometry.AbsoluteToLocal(AbsolutePosition);

			const float Scale = ParentGeometry.Scale;
			return LocalPosition * Scale;
		}
	}
	return FVector2f::ZeroVector;
}

FVector2f SUMGOutlinerDetails::GetWidgetViewportPosition() const
{
	if (Widget.IsValid())
	{
		if (const UGameViewportClient* ViewportClient = Widget->GetWorld()->GetGameViewport())
		{
			const FGeometry& Geometry = Widget->GetTickSpaceGeometry();
			const FVector2D AbsolutePosition = Geometry.GetAbsolutePosition();

			const FGeometry& ViewportGeometry = ViewportClient->GetGameViewportWidget()->GetTickSpaceGeometry();
			const FVector2f LocalPosition = ViewportGeometry.AbsoluteToLocal(AbsolutePosition);

			const float Scale = ViewportGeometry.Scale;
			return LocalPosition * Scale;
		}
	}
	return FVector2f::ZeroVector;
}

FVector2f SUMGOutlinerDetails::GetWidgetScreenPosition() const
{
	if (Widget.IsValid())
	{
		const FGeometry& Geometry = Widget->GetTickSpaceGeometry();
		return Geometry.GetAbsolutePosition();
	}
	return FVector2f::ZeroVector;
}

float SUMGOutlinerDetails::GetWidgetGeometryScale() const
{
	if (Widget.IsValid())
	{
		const FGeometry& Geometry = Widget->GetTickSpaceGeometry();
		return Geometry.Scale;
	}
	return 0.0f;
}

FVector2D SUMGOutlinerDetails::GetWidgetRenderTransformPivot() const
{
	if (Widget.IsValid())
	{
		return Widget->GetRenderTransformPivot();
	}
	return FVector2D::ZeroVector;
}

FVector2d SUMGOutlinerDetails::GetWidgetRenderTransformScale() const
{
	if (Widget.IsValid())
	{
		const FWidgetTransform& WidgetRenderTransform = Widget->GetRenderTransform();
		return WidgetRenderTransform.Scale;
	}
	return FVector2d::ZeroVector;
}

FString SUMGOutlinerDetails::GetWidgetTickSpaceGeometryString() const
{
	if (Widget.IsValid())
	{
		const FGeometry& Geometry = Widget->GetTickSpaceGeometry();
		return Geometry.ToString();
	}
	return TEXT("");
}

FString SUMGOutlinerDetails::GetWidgetPaintSpaceGeometryString() const
{
	if (Widget.IsValid())
	{
		const FGeometry& Geometry = Widget->GetPaintSpaceGeometry();
		return Geometry.ToString();
	}
	return TEXT("");
}

#pragma endregion Transform

#pragma region DetailsView

TSharedPtr<IDetailsView> SUMGOutlinerDetails::GetDetailsView()
{
	if (!DetailsView.IsValid())
	{
		FDetailsViewArgs DetailsViewArgs;
		{
			DetailsViewArgs.NotifyHook = this;
			DetailsViewArgs.bAllowSearch = true;
			DetailsViewArgs.bHideSelectionTip = true;
			DetailsViewArgs.bLockable = false;
			DetailsViewArgs.bSearchInitialKeyFocus = true;
			DetailsViewArgs.bUpdatesFromSelection = false;
			DetailsViewArgs.bShowOptions = true;
			DetailsViewArgs.bShowModifiedPropertiesOption = true;
			DetailsViewArgs.bShowObjectLabel = false;
			DetailsViewArgs.bCustomNameAreaLocation = true;
			DetailsViewArgs.bCustomFilterAreaLocation = true;
			DetailsViewArgs.NameAreaSettings = FDetailsViewArgs::HideNameArea;
			DetailsViewArgs.bAllowMultipleTopLevelObjects = true;
			DetailsViewArgs.bShowScrollBar = true;
			DetailsViewArgs.bAllowFavoriteSystem = true;
			DetailsViewArgs.bShowPropertyMatrixButton = true;
			DetailsViewArgs.bShowCustomFilterOption = false;
			DetailsViewArgs.ViewIdentifier = "UMGOutlinerDetails";
		}
		FPropertyEditorModule& PropertyEditorModule = FModuleManager::GetModuleChecked<FPropertyEditorModule>(
			"PropertyEditor"
		);
		DetailsView = PropertyEditorModule.CreateDetailView(DetailsViewArgs);
		DetailsView->OnFinishedChangingProperties().AddRaw(this, &SUMGOutlinerDetails::OnDetailsViewFinishedChangingProperties);
	}
	return DetailsView;
}

void SUMGOutlinerDetails::OnDetailsViewFinishedChangingProperties(const FPropertyChangedEvent& PropertyChangedEvent) const
{
	if (Widget.IsValid())
	{
		OnFinishedChangingProperties.Broadcast(Widget.Get(), PropertyChangedEvent);
	}
}

void SUMGOutlinerDetails::NotifyPreChange(FProperty* PropertyAboutToChange)
{
	if (!Widget.IsValid() || !GEditor || !GEditor->Trans || !GEditor->Trans->IsActive())
	{
		return;
	}

	// 运行时 PIE 控件挂在 /Engine/Transient 下的 GameInstance 中，引擎停止 PIE 时不会自动清理其事务记录
	if (FUMGOutlinerUtils::IsPIEObject(Widget.Get()))
	{
		// 在对象写入 Undo 缓冲前取消当前事务，避免强引用泄漏 GameInstance，同时保留编辑器的既有撤销/重做栈
		GEditor->CancelTransaction(0);
	}
}

#pragma endregion DetailsView

void SUMGOutlinerDetails::SetWidget(const TWeakObjectPtr<UWidget> InWidget)
{
	Widget = InWidget;

	bIsDynamicUserWidget = false;
	if (const UUserWidget* UserWidget = Cast<UUserWidget>(Widget))
	{
		bIsDynamicUserWidget = !FUMGOutlinerUtils::IsStaticUserWidget(UserWidget);
	}

	if (Widget.IsValid())
	{
		FEditorClassUtils::FSourceLinkParams SourceLinkParams;
		SourceLinkParams.bUseDefaultFormat = true;
		ClassLinkArea->SetContent(FEditorClassUtils::GetSourceLink(Widget->GetClass(), SourceLinkParams));
	}
	else
	{
		ClassLinkArea->SetContent(SNullWidget::NullWidget);
	}

	if (DetailsView.IsValid())
	{
		DetailsView->SetObject(InWidget.Get());
	}
}

#undef LOCTEXT_NAMESPACE
