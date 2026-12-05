// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#pragma once

#include "Components/Widget.h"
#include "Misc/NotifyHook.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class IDetailsView;
class SBox;
class SSplitter;

typedef SListView<TSharedPtr<class FUMGOutlinerDetailsPropertyItem>> SUMGOutlinerDetailsPropertyListView;

class SUMGOutlinerDetails : public SCompoundWidget, public FNotifyHook
{
public:
	SLATE_BEGIN_ARGS(SUMGOutlinerDetails)
		{
		}

	SLATE_END_ARGS()

public:
	virtual ~SUMGOutlinerDetails() override
	{
	}

	void Construct(const FArguments& InArgs);

private:
	TWeakObjectPtr<UWidget> Widget;
	bool bIsDynamicUserWidget = false;

	TSharedPtr<SBox> ClassLinkArea;

	TSharedPtr<SSplitter> ContentSplitter;

	TSharedPtr<SWidget> TransformView;
	TSharedPtr<SWidget> TransformTitleView;
	TSharedPtr<SUMGOutlinerDetailsPropertyListView> TransformListView;
	TArray<TSharedPtr<FUMGOutlinerDetailsPropertyItem>> TransformListItemsSource;

	TSharedPtr<IDetailsView> DetailsView;

	mutable float CachedTransformRowSizePercent = -1.0f;

private:
	EVisibility GetContentVisibility() const;
	EVisibility GetPlaceholderVisibility() const;

	const FSlateBrush* GetWidgetClassIcon() const;
	FText GetWidgetClassIconTooltipText() const;
	FText GetWidgetNameText() const;
	EVisibility GetWidgetVariableVisibility() const;
	ECheckBoxState GetWidgetVariableCheckBoxState() const;

	const FSlateBrush* GetTransformExpanderImage() const;
	FReply OnTransformExpanderClicked();
	float GetTransformRowSizePercent() const;
	void OnTransformRowResized(float InFillPercent);
	float GetDetailsRowSizePercent() const;
	void OnDetailsRowResized(float InFillPercent);
	TSharedPtr<SUMGOutlinerDetailsPropertyListView> GetTransformListView();
	TSharedRef<ITableRow> OnTransformListViewGenerateRow(TSharedPtr<FUMGOutlinerDetailsPropertyItem> InItemData, const TSharedRef<STableViewBase>& InOwnerTableView);

	TSharedPtr<IDetailsView> GetDetailsView();
	void OnDetailsViewFinishedChangingProperties(const FPropertyChangedEvent& PropertyChangedEvent) const;

	using FNotifyHook::NotifyPreChange;

	/**
	 * 属性即将修改前的框架通知回调
	 * @param PropertyAboutToChange 即将被修改的属性
	 */
	virtual void NotifyPreChange(FProperty* PropertyAboutToChange) override;

private:
	FVector2d GetWidgetDesiredSize() const;
	FVector2f GetWidgetLocalSize() const;

	FVector2f GetWidgetLocalPosition() const;
	FVector2f GetWidgetViewportPosition() const;
	FVector2f GetWidgetScreenPosition() const;

	float GetWidgetGeometryScale() const;

	FVector2D GetWidgetRenderTransformPivot() const;
	FVector2d GetWidgetRenderTransformScale() const;

	FString GetWidgetTickSpaceGeometryString() const;
	FString GetWidgetPaintSpaceGeometryString() const;

public:
	DECLARE_MULTICAST_DELEGATE_TwoParams(FOnFinishedChangingProperties, const TObjectPtr<UWidget>, const FPropertyChangedEvent&);
	FOnFinishedChangingProperties OnFinishedChangingProperties;

public:
	void SetWidget(const TWeakObjectPtr<UWidget> InWidget);
};
