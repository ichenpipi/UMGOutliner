// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#include "UMGOutlinerSubsystem.h"

#include "UMGOutlinerEditor.h"
#include "UMGOutlinerWidgets.h"
#include "UMGOutlinerWidgetVisualizer.h"
#include "Blueprint/GameViewportSubsystem.h"
#include "CoreGlobals.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Modules/ModuleManager.h"

namespace
{
	/** 所有 PIE 实例共用的控件树刷新请求标记 */
	bool bMarkedRefreshNeeded = false;

	/** 最近一次自动刷新控件树的引擎帧号，初始值表示尚未刷新 */
	uint64 LastAutoRefreshFrame = MAX_uint64;
}

UUMGOutlinerSubsystem::UUMGOutlinerSubsystem()
{
}

UUMGOutlinerSubsystem::~UUMGOutlinerSubsystem()
{
}

bool UUMGOutlinerSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UGameInstance* GameInstance = CastChecked<UGameInstance>(Outer);
	return !GameInstance->IsDedicatedServerInstance();
}

void UUMGOutlinerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 游戏视口创建
	UGameViewportClient::OnViewportCreated().AddUObject(this, &UUMGOutlinerSubsystem::OnGameViewportCreated);

	// 帧末（实际上并非当前帧末？）
	// FCoreDelegates::OnEndFrame.AddUObject(this, &UUMGOutlinerSubsystem::OnEndFrame);

	// 游戏视口控件添加/移除
	if (UGameViewportSubsystem* GameViewportSubsystem = UGameViewportSubsystem::Get())
	{
		GameViewportSubsystem->OnWidgetAdded.AddUObject(this, &UUMGOutlinerSubsystem::OnGameViewportWidgetAdded);
		GameViewportSubsystem->OnWidgetRemoved.AddUObject(this, &UUMGOutlinerSubsystem::OnGameViewportWidgetRemoved);
	}
}

void UUMGOutlinerSubsystem::Deinitialize()
{
	// 游戏视口创建
	UGameViewportClient::OnViewportCreated().RemoveAll(this);

	// 帧末
	// FCoreDelegates::OnEndFrame.RemoveAll(this);

	// 游戏视口控件添加/移除
	if (UGameViewportSubsystem* GameViewportSubsystem = UGameViewportSubsystem::Get())
	{
		GameViewportSubsystem->OnWidgetAdded.RemoveAll(this);
		GameViewportSubsystem->OnWidgetRemoved.RemoveAll(this);
	}

	// 移除控件可视化器
	RemoveWidgetVisualizerFromViewport();

	// 释放控件引用
	RootWidgets.Reset();

	Super::Deinitialize();
}

void UUMGOutlinerSubsystem::Tick(float DeltaTime)
{
	if (Settings.bEnableRefreshEveryFrame || bMarkedRefreshNeeded)
	{
		// 刷新控件树
		if (Settings.bEnableAutoRefresh)
		{
			RefreshWidgetsView();
		}
		else
		{
			// 关闭自动刷新时丢弃待刷新请求
			bMarkedRefreshNeeded = false;
		}
	}
}

TStatId UUMGOutlinerSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UUMGOutlinerSubsystem, STATGROUP_Tickables);
}

void UUMGOutlinerSubsystem::OnGameViewportCreated()
{
	// 添加控件可视化器到游戏视口
	AddWidgetVisualizerToViewport();
}

// void UUMGOutlinerSubsystem::OnEndFrame()
// {
// 	// UE_LOG(LogTemp, Log, TEXT("[UMGOutliner][UUMGOutlinerSubsystem] OnEndFrame()"))
// }

void UUMGOutlinerSubsystem::OnGameViewportWidgetAdded(UWidget* InWidget, ULocalPlayer* InLocalPlayer)
{
	RequestRefresh();
}

void UUMGOutlinerSubsystem::OnGameViewportWidgetRemoved(UWidget* InWidget)
{
	RequestRefresh();
}

#pragma region WidgetVisualizer

void UUMGOutlinerSubsystem::AddWidgetVisualizerToViewport()
{
	UGameViewportClient* GameViewport = GetGameInstance()->GetGameViewportClient();
	if (!GameViewport)
	{
		return;
	}
	// 创建控件可视化器
	if (!WidgetVisualizerPtr.IsValid())
	{
		SAssignNew(WidgetVisualizerPtr, SUMGOutlinerWidgetVisualizer);
	}
	// 绑定拾取控件回调
	WidgetVisualizerPtr->OnPickedWidget.BindUObject(this, &UUMGOutlinerSubsystem::OnWidgetVisualizerPickedWidget);
	// 添加到游戏视口
	GameViewport->AddViewportWidgetContent(WidgetVisualizerPtr.ToSharedRef(), MAX_int32);
}

void UUMGOutlinerSubsystem::RemoveWidgetVisualizerFromViewport()
{
	if (WidgetVisualizerPtr.IsValid())
	{
		if (UGameViewportClient* GameViewport = GetGameInstance()->GetGameViewportClient())
		{
			GameViewport->RemoveViewportWidgetContent(WidgetVisualizerPtr.ToSharedRef());
		}
		WidgetVisualizerPtr.Reset();
	}
}

void UUMGOutlinerSubsystem::OnWidgetVisualizerPickedWidget(const TWeakObjectPtr<UWidget> InWidget)
{
	FUMGOutlinerEditorModule& EditorModule = FModuleManager::LoadModuleChecked<FUMGOutlinerEditorModule>(
		UMGOutlinerEditorModuleName
	);
	// 在控件树上选中目标控件
	const TSharedPtr<SUMGOutlinerWidgets>& WidgetsViewPtr = EditorModule.GetWidgetsView().Pin();
	if (WidgetsViewPtr.IsValid())
	{
		WidgetsViewPtr->SetSelection(InWidget);
		// 聚焦到控件树，确保能够接收到KeyDown事件
		WidgetsViewPtr->FocusToTreeView();
	}
}

#pragma endregion WidgetVisualizer

#pragma region WidgetsView

void UUMGOutlinerSubsystem::RefreshWidgetsView()
{
	// 同一帧只刷一次控件树
	if (LastAutoRefreshFrame == GFrameCounter)
	{
		return;
	}

	FUMGOutlinerEditorModule& EditorModule = FModuleManager::LoadModuleChecked<FUMGOutlinerEditorModule>(
		UMGOutlinerEditorModuleName
	);
	if (EditorModule.IsWidgetsTabForeground())
	{
		const TSharedPtr<SUMGOutlinerWidgets>& WidgetsViewPtr = EditorModule.GetWidgetsView().Pin();
		if (WidgetsViewPtr.IsValid())
		{
			LastAutoRefreshFrame = GFrameCounter;
			bMarkedRefreshNeeded = false;
			WidgetsViewPtr->Refresh();
		}
	}
}

void UUMGOutlinerSubsystem::SetEnablePickingMode(const bool bInIsPicking)
{
	if (WidgetVisualizerPtr.IsValid())
	{
		WidgetVisualizerPtr->SetEnablePickingMode(bInIsPicking);
	}
}

bool UUMGOutlinerSubsystem::IsInPickingMode() const
{
	if (WidgetVisualizerPtr.IsValid())
	{
		return WidgetVisualizerPtr->IsInPickingMode();
	}
	return false;
}

void UUMGOutlinerSubsystem::SetWidgetsVisualization(const TArray<TWeakObjectPtr<UWidget>>& InWidgets)
{
	if (WidgetVisualizerPtr.IsValid())
	{
		WidgetVisualizerPtr->SetSelection(InWidgets);
	}
}

#pragma endregion WidgetsView

#pragma region Custom

UUMGOutlinerSubsystem* UUMGOutlinerSubsystem::Get(const UWorld* InWorld)
{
	return InWorld ? Get(InWorld->GetGameInstance()) : nullptr;
}

UUMGOutlinerSubsystem* UUMGOutlinerSubsystem::Get(const UGameInstance* InGameInstance)
{
	return InGameInstance ? InGameInstance->GetSubsystem<UUMGOutlinerSubsystem>() : nullptr;
}

void UUMGOutlinerSubsystem::RequestRefresh()
{
	bMarkedRefreshNeeded = true;
}

void UUMGOutlinerSubsystem::SetRootWidgets(const TArray<TSharedPtr<SWidget>>& InRootWidgets)
{
	RootWidgets.Reset(InRootWidgets.Num());
	for (const TSharedPtr<SWidget>& RootWidget : InRootWidgets)
	{
		if (RootWidget.IsValid())
		{
			RootWidgets.AddUnique(TWeakPtr<SWidget>(RootWidget));
		}
	}
	RequestRefresh();
}

TArray<TSharedPtr<SWidget>> UUMGOutlinerSubsystem::GetRootWidgets() const
{
	TArray<TSharedPtr<SWidget>> ValidRootWidgets;
	ValidRootWidgets.Reserve(RootWidgets.Num());
	for (const TWeakPtr<SWidget>& RootWidget : RootWidgets)
	{
		if (TSharedPtr<SWidget> Widget = RootWidget.Pin())
		{
			ValidRootWidgets.Add(MoveTemp(Widget));
		}
	}
	return ValidRootWidgets;
}

void UUMGOutlinerSubsystem::RegisterWidgetComponent(UWidgetComponent* InWidgetComponent)
{
	RegisteredWidgetComponents.Add(InWidgetComponent);
	RequestRefresh();
}

void UUMGOutlinerSubsystem::UnregisterWidgetComponent(UWidgetComponent* InWidgetComponent)
{
	RegisteredWidgetComponents.Remove(InWidgetComponent);
	RequestRefresh();
}

TSet<TWeakObjectPtr<UWidgetComponent>> UUMGOutlinerSubsystem::GetRegisteredWidgetComponents() const
{
	return RegisteredWidgetComponents;
}

#pragma endregion Custom
