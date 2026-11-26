// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#pragma once

/** 是否使用 Widget Reflector 来拾取控件 */
#define UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER 0

#if UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER
#include "Components/Widget.h"
#include "Framework/Application/IWidgetReflector.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FWidgetPickerPickedWidget, TWeakObjectPtr<UWidget>)

enum class EWidgetPickingMode : uint8
{
	None = 0,
	Focus,
	HitTesting,
	Drawable
};

class FUMGOutlinerWidgetPicker : public TSharedFromThis<FUMGOutlinerWidgetPicker>, public IWidgetReflector
{
	//~ Begin IWidgetReflector Interface

public:
	virtual void OnWidgetPicked() override;

	virtual bool IsShowingFocus() const override;

	virtual bool IsInPickingMode() const override;

	virtual bool IsVisualizingLayoutUnderCursor() const override;

	virtual int32 Visualize(const FWidgetPath& InWidgetsToVisualize, FSlateWindowElementList& OutDrawElements, int32 LayerId) override;

	virtual void SetWidgetsToVisualize(const FWidgetPath& InWidgetsToVisualize) override;

	virtual void SetSourceAccessDelegate(FAccessSourceCode InDelegate) override;

	virtual void SetAssetAccessDelegate(FAccessAsset InDelegate) override;

	virtual bool ReflectorNeedsToDrawIn(TSharedRef<SWindow> ThisWindow) const override;

	//~ End IWidgetReflector Interface

protected:
	/** 当前的拾取模式 */
	EWidgetPickingMode PickingMode = EWidgetPickingMode::None;

	/** 当前拾取的控件 */
	TWeakPtr<SWidget> PickedSlateWidget;

public:
	/** 拾取控件的回调 */
	FWidgetPickerPickedWidget OnPickedWidgetDelegate;

	/** 拾取结束的回调 */
	FSimpleMulticastDelegate OnPickingEndedDelegate;

protected:
	/**
	 * 检查拾取
	 * @param InWidgetPath 
	 */
	void OnPicking(const FWidgetPath& InWidgetPath);

	/**
	 * 拾取控件
	 * @param InWidget 
	 */
	void OnPickedWidget(UWidget* InWidget) const;

	/**
	 * 拾取结束
	 */
	void OnPickingEnded() const;

public:
	/**
	 * 设置拾取模式
	 * @param InMode 拾取模式
	 */
	void SetPickingMode(const EWidgetPickingMode InMode);

	/**
	 * 设置启用拾取模式
	 * @param bEnablePickingMode 是否启用拾取模式
	 */
	void SetEnablePickingMode(const bool bEnablePickingMode);
};

#endif // UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER
