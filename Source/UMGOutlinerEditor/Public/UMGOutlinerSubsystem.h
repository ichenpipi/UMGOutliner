// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#pragma once

#include "UMGOutlinerEditorSettings.h"
#include "Components/Widget.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "Components/WidgetComponent.h"

#include "UMGOutlinerSubsystem.generated.h"

class UGameInstance;
class SWidget;
class SUMGOutlinerWidgetVisualizer;
class SUMGOutlinerWidgets;

UCLASS()
class UMGOUTLINEREDITOR_API UUMGOutlinerSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	UUMGOutlinerSubsystem();

	virtual ~UUMGOutlinerSubsystem() override;

	// ~Begin UGameInstanceSubsystem Interface

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	virtual void Deinitialize() override;

	// ~End UGameInstanceSubsystem Interface

	// ~Begin FTickableGameObject Interface

public:
	virtual void Tick(float DeltaTime) override;

	virtual TStatId GetStatId() const override;

	// ~End FTickableGameObject Interface

private:
	UUMGOutlinerEditorSettings& Settings = *GetMutableDefault<UUMGOutlinerEditorSettings>();

	TSharedPtr<SUMGOutlinerWidgetVisualizer> WidgetVisualizerPtr;

	TArray<TWeakPtr<SWidget>> RootWidgets;

	TSet<TWeakObjectPtr<UWidgetComponent>> RegisteredWidgetComponents;

private:
	void OnGameViewportCreated();

	// void OnEndFrame();

	void OnGameViewportWidgetAdded(UWidget* InWidget, ULocalPlayer* InLocalPlayer);

	void OnGameViewportWidgetRemoved(UWidget* InWidget);

	void AddWidgetVisualizerToViewport();

	void RemoveWidgetVisualizerFromViewport();

	void OnWidgetVisualizerPickedWidget(TWeakObjectPtr<UWidget> InWidget);

	void RefreshWidgetsView();

public:
	void SetEnablePickingMode(bool bInIsPicking);

	bool IsInPickingMode() const;

	void SetWidgetsVisualization(const TArray<TWeakObjectPtr<UWidget>>& InWidgets);

public:
	static UUMGOutlinerSubsystem* Get(const UWorld* InWorld);

	static UUMGOutlinerSubsystem* Get(const UGameInstance* InGameInstance);

	void RequestRefresh();

	void SetRootWidgets(const TArray<TSharedPtr<SWidget>>& InRootWidgets);

	TArray<TSharedPtr<SWidget>> GetRootWidgets() const;

	void RegisterWidgetComponent(UWidgetComponent* InWidgetComponent);

	void UnregisterWidgetComponent(UWidgetComponent* InWidgetComponent);

	TSet<TWeakObjectPtr<UWidgetComponent>> GetRegisteredWidgetComponents() const;
};
