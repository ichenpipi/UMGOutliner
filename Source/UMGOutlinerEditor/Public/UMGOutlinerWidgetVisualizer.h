// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#pragma once

#include "Components/Widget.h"
#include "Widgets/SCompoundWidget.h"

DECLARE_DELEGATE_OneParam(FWidgetVisualizerPickedWidget, TWeakObjectPtr<UWidget>)

class SUMGOutlinerWidgetVisualizer : public SCompoundWidget
{
	using Super = SCompoundWidget;

public:
	SLATE_BEGIN_ARGS(SUMGOutlinerWidgetVisualizer)
		{
			_Visibility = EVisibility::HitTestInvisible;
		}

	SLATE_END_ARGS()

public:
	virtual void Construct(const FArguments& InArgs);

	//~ Begin SWidget Overrides

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	//~ End SWidget Overrides

private:
	bool bInPickingMode = false;

	TArray<TWeakObjectPtr<UWidget>> PickedWidgets;

	TArray<TWeakObjectPtr<UWidget>> SelectedWidgets;

private:
	int32 DrawWidgetsVisualization(
		const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled,
		const TArray<TWeakObjectPtr<UWidget>>& InWidgets
	) const;

	void GetWidgetsUnderMouse(OUT TArray<TWeakObjectPtr<UWidget>>& OutWidgets) const;

	void UpdateSelfVisibility();

public:
	FWidgetVisualizerPickedWidget OnPickedWidget;

public:
	void SetSelection(const TArray<TWeakObjectPtr<UWidget>>& InWidgets);

	void ClearSelection();

	void SetEnablePickingMode(const bool bEnable);

	bool IsInPickingMode() const;
};
