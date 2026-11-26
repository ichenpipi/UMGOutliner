// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#include "UMGOutlinerWidgetPicker.h"

#if UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER

#include "Framework/Application/SlateApplication.h"
#include "Layout/WidgetPath.h"
#include "Misc/UMGOutlinerUtils.h"

void FUMGOutlinerWidgetPicker::OnWidgetPicked()
{
	OnPickingEnded();
	SetPickingMode(EWidgetPickingMode::None);
}

bool FUMGOutlinerWidgetPicker::IsInPickingMode() const
{
	return PickingMode != EWidgetPickingMode::None;
}

bool FUMGOutlinerWidgetPicker::IsShowingFocus() const
{
	return PickingMode == EWidgetPickingMode::Focus;
}

bool FUMGOutlinerWidgetPicker::IsVisualizingLayoutUnderCursor() const
{
	return PickingMode == EWidgetPickingMode::HitTesting || PickingMode == EWidgetPickingMode::Drawable;
}

int32 FUMGOutlinerWidgetPicker::Visualize(const FWidgetPath& InWidgetsToVisualize, FSlateWindowElementList& OutDrawElements, int32 LayerId)
{
	if (IsInPickingMode())
	{
		OnPicking(InWidgetsToVisualize);
	}

	return LayerId;
}

void FUMGOutlinerWidgetPicker::SetWidgetsToVisualize(const FWidgetPath& InWidgetsToVisualize)
{
}

void FUMGOutlinerWidgetPicker::SetSourceAccessDelegate(FAccessSourceCode InDelegate)
{
}

void FUMGOutlinerWidgetPicker::SetAssetAccessDelegate(FAccessAsset InDelegate)
{
}

bool FUMGOutlinerWidgetPicker::ReflectorNeedsToDrawIn(TSharedRef<SWindow> ThisWindow) const
{
	return false;
}

void FUMGOutlinerWidgetPicker::OnPicking(const FWidgetPath& InWidgetPath)
{
	if (!InWidgetPath.IsValid())
	{
		return;
	}

	// 避免重复触发拾取
	if (InWidgetPath.GetLastWidget() == PickedSlateWidget)
	{
		return;
	}
	PickedSlateWidget = InWidgetPath.GetLastWidget();

	// 获取最上层的UMG控件
	if (UWidget* Widget = FUMGOutlinerUtils::GetLeafMostSourceWidget(InWidgetPath))
	{
		OnPickedWidget(Widget);
	}
}

void FUMGOutlinerWidgetPicker::OnPickedWidget(UWidget* InWidget) const
{
	OnPickedWidgetDelegate.Broadcast(InWidget);
}

void FUMGOutlinerWidgetPicker::OnPickingEnded() const
{
	OnPickingEndedDelegate.Broadcast();
}

void FUMGOutlinerWidgetPicker::SetPickingMode(const EWidgetPickingMode InMode)
{
	PickingMode = InMode;

	// 当前是否在拾取模式中
	if (IsInPickingMode())
	{
		// 确保当前启用的WidgetReflector是我们的WidgetPicker
		FSlateApplication::Get().SetWidgetReflector(SharedThis(this));
	}
	else
	{
		// 清理临时数据
		PickedSlateWidget.Reset();
	}
}

void FUMGOutlinerWidgetPicker::SetEnablePickingMode(const bool bEnablePickingMode)
{
	SetPickingMode(bEnablePickingMode ? EWidgetPickingMode::HitTesting : EWidgetPickingMode::None);
}

#endif // UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER
