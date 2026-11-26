// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#include "UMGOutlinerWidgetVisualizer.h"

#include "Engine/GameViewportClient.h"
#include "Engine/GameInstance.h"
#include "Engine/Engine.h"
#include "Framework/Application/SlateApplication.h"
#include "Types/InvisibleToWidgetReflectorMetaData.h"
#include "Widgets/SViewport.h"

#define LOCTEXT_NAMESPACE "UMGOutlinerEditorModule"

void SUMGOutlinerWidgetVisualizer::Construct(const FArguments& InArgs)
{
	// 让当前控件对 WidgetReflector 不可见，避免被其拾取
	AddMetadata(MakeShared<FInvisibleToWidgetReflectorMetaData>());

	// 设为易变，避免在 GI 开启时表现异常
	ForceVolatile(true);

	// 更新自身可见性
	UpdateSelfVisibility();
}

void SUMGOutlinerWidgetVisualizer::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	// 清空容器
	PickedWidgets.Empty();
	// 是否在拾取模式
	if (IsInPickingMode())
	{
		// 获取当前鼠标位置下的控件
		GetWidgetsUnderMouse(PickedWidgets);
		// 在控件树里选中控件
		if (!PickedWidgets.IsEmpty())
		{
			OnPickedWidget.ExecuteIfBound(PickedWidgets[0]);
		}
	}
}

int32 SUMGOutlinerWidgetVisualizer::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	FSlateClippingZone ClippingZone(AllottedGeometry);
	OutDrawElements.PushClip(ClippingZone);

	LayerId = Super::OnPaint(
		Args, AllottedGeometry,
		MyCullingRect, OutDrawElements,
		LayerId, InWidgetStyle,
		bParentEnabled
	);

	// 拾取控件
	if (PickedWidgets.Num() > 0)
	{
		LayerId = DrawWidgetsVisualization(
			Args, AllottedGeometry,
			MyCullingRect, OutDrawElements,
			LayerId, InWidgetStyle,
			bParentEnabled,
			PickedWidgets
		);
	}

	// 高亮控件
	if (SelectedWidgets.Num() > 0)
	{
		LayerId = DrawWidgetsVisualization(
			Args, AllottedGeometry,
			MyCullingRect, OutDrawElements,
			LayerId, InWidgetStyle,
			bParentEnabled,
			SelectedWidgets
		);
	}

	OutDrawElements.PopClip();
	return LayerId;
}

int32 SUMGOutlinerWidgetVisualizer::DrawWidgetsVisualization(
	const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle,
	bool bParentEnabled,
	const TArray<TWeakObjectPtr<UWidget>>& InWidgets
) const
{
	const FVector2f PaintSizeOffset = FVector2f(0.0f, 0.0f); // 尺寸偏移
	const FVector2f PaintPositionOffset = FVector2f(0.0f, 1.0f); // 位置偏移

	for (int i = 0; i < InWidgets.Num(); ++i)
	{
		TWeakObjectPtr<UWidget> Widget = InWidgets[i];
		if (!Widget.IsValid())
		{
			continue;
		}
		const TSharedPtr<SWidget> SlateWidget = Widget->TakeWidget();
		if (!SlateWidget.IsValid())
		{
			continue;
		}

		// 变换
		const FGeometry& Geometry = SlateWidget->GetPaintSpaceGeometry();
		const FVector2f AbsolutePosition = Geometry.GetAbsolutePosition();
		const FVector2f AbsoluteSize = Geometry.GetAbsoluteSize();
		const FVector2f LocalPosition = AllottedGeometry.AbsoluteToLocal(AbsolutePosition);
		const FVector2f LocalBoundEndPoint = AllottedGeometry.AbsoluteToLocal(AbsolutePosition + AbsoluteSize);
		const FVector2f LocalSize = LocalBoundEndPoint - LocalPosition;
		const FPaintGeometry StrokeGeometry = AllottedGeometry.ToPaintGeometry(
			LocalSize + PaintSizeOffset,
			FSlateLayoutTransform(LocalPosition + PaintPositionOffset)
		);

		// 颜色
		constexpr FLinearColor TopmostColor = FLinearColor(1.0f, 0.0f, 0.0f);
		constexpr FLinearColor LeafmostColor = FLinearColor(0.0f, 1.0f, 0.0f);
		const float ColorFactor = static_cast<float>(i) / static_cast<float>(InWidgets.Num());
		const FLinearColor StrokeColor = FMath::Lerp(TopmostColor, LeafmostColor, 1 - ColorFactor);

		// 绘制
		// If the size is 0 in any dimension, we're going to draw a line to represent the widget, since it's going to take up
		// padding space since it's visible, even though it's zero sized.
		if (FMath::IsNearlyZero(LocalSize.X) || FMath::IsNearlyZero(LocalSize.Y))
		{
			// 线
			TArray<FVector2D> LinePoints{FVector2D::ZeroVector, FVector2D(LocalSize)};
			FSlateDrawElement::MakeLines(
				OutDrawElements,
				++LayerId,
				StrokeGeometry,
				LinePoints,
				ESlateDrawEffect::None,
				StrokeColor,
				true,
				2
			);
		}
		else
		{
			// 矩形
			FSlateBrush StrokeBrush;
			StrokeBrush.DrawAs = ESlateBrushDrawType::Border; // 绘制模式设为边框
			StrokeBrush.Margin = FMargin(1); // 线宽
			FSlateDrawElement::MakeBox(
				OutDrawElements,
				++LayerId,
				StrokeGeometry,
				&StrokeBrush,
				// FCoreStyle::Get().GetBrush(TEXT("Debug.Border")),
				ESlateDrawEffect::None,
				StrokeColor
			);
		}
	}

	return LayerId;
}

void SUMGOutlinerWidgetVisualizer::GetWidgetsUnderMouse(OUT TArray<TWeakObjectPtr<UWidget>>& OutWidgets) const
{
	OutWidgets.Empty();

	// 获取鼠标位置
	FSlateApplication& SlateApplication = FSlateApplication::Get();
	const FVector2D MousePosInScreen = SlateApplication.GetCursorPos();

	// 鼠标位置是否在Viewport内
	const TSharedPtr<SViewport> ViewportWidget = GEngine->GetGameViewportWidget();
	const FGeometry ViewportGeometry = ViewportWidget->GetCachedGeometry();
	if (ViewportGeometry.GetRenderBoundingRect().ContainsPoint(MousePosInScreen))
	{
		// 获取鼠标位置下的控件
		const TArray<TSharedRef<SWindow>>& Windows = SlateApplication.GetInteractiveTopLevelWindows();
		const FWidgetPath HitWidgetPath = SlateApplication.LocateWindowUnderMouse(MousePosInScreen, Windows);
		if (HitWidgetPath.IsValid())
		{
			// 获取顶部的Slate控件
			const TSharedRef<SWidget> SlateWidget = HitWidgetPath.Widgets.Last().Widget;
			// 通过反射元数据获取UMG控件
			const TSharedPtr<FReflectionMetaData> WidgetMetaData = SlateWidget->GetMetaData<FReflectionMetaData>();
			if (WidgetMetaData.IsValid() && WidgetMetaData->SourceObject.IsValid())
			{
				const TWeakObjectPtr UMGWidget = Cast<UWidget>(WidgetMetaData->SourceObject.Get());
				if (UMGWidget.IsValid())
				{
					OutWidgets.Add(UMGWidget);
				}
			}
		}
	}
}

void SUMGOutlinerWidgetVisualizer::UpdateSelfVisibility()
{
	// 拾取中
	if (IsInPickingMode())
	{
		SetVisibility(EVisibility::HitTestInvisible);
		return;
	}
	// 高亮中
	if (SelectedWidgets.Num() > 0)
	{
		SetVisibility(EVisibility::HitTestInvisible);
		return;
	}
	// 隐藏
	SetVisibility(EVisibility::Hidden);
}

void SUMGOutlinerWidgetVisualizer::SetSelection(const TArray<TWeakObjectPtr<UWidget>>& InWidgets)
{
	SelectedWidgets = InWidgets;
	UpdateSelfVisibility();
};

void SUMGOutlinerWidgetVisualizer::ClearSelection()
{
	SelectedWidgets.Reset();
	UpdateSelfVisibility();
};

void SUMGOutlinerWidgetVisualizer::SetEnablePickingMode(const bool bEnable)
{
	bInPickingMode = bEnable;
	UpdateSelfVisibility();
};

bool SUMGOutlinerWidgetVisualizer::IsInPickingMode() const
{
	return bInPickingMode;
};

#undef LOCTEXT_NAMESPACE
