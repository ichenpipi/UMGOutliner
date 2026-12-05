// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

static const FName UMGOutlinerEditorModuleName("UMGOutlinerEditor");

static const FName UMGOutlinerWidgetsTabName("UMGOutlinerWidgets");
static const FName UMGOutlinerDetailsTabName("UMGOutlinerDetails");
static const FName UMGOutlinerAnimationsTabName("UMGOutlinerAnimations");

class FUMGOutlinerEditorModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	TSharedPtr<class FUICommandList> PluginCommands;

	TWeakPtr<class SDockTab> WidgetsTabPtr;
	TWeakPtr<class SUMGOutlinerWidgets> WidgetsViewPtr;
	TWeakPtr<class SUMGOutlinerDetails> DetailsViewPtr;
	TWeakPtr<class SUMGOutlinerAnimations> AnimationsViewPtr;

private:
	TSharedRef<class SDockTab> OnSpawnWidgetsTab(const class FSpawnTabArgs& SpawnTabArgs);
	TSharedRef<class SDockTab> OnSpawnDetailsTab(const class FSpawnTabArgs& SpawnTabArgs);
	TSharedRef<class SDockTab> OnSpawnAnimationsTab(const class FSpawnTabArgs& SpawnTabArgs);

	void RegisterTabs();
	void UnregisterTabs();

	void OnEditorClose();

	/**
	 * PIE 结束回调
	 * @param bIsSimulating 是否为模拟运行模式
	 */
	void OnEndPIE(const bool bIsSimulating);

	void OnWidgetsTabClosed(TSharedRef<SDockTab> Tab);
	void OnDetailsTabClosed(TSharedRef<SDockTab> Tab);
	void OnAnimationsTabClosed(TSharedRef<SDockTab> Tab);

	void RegisterToolBarMenu();
	void PopulateToolBarMenu(class UToolMenu* InMenu);

public:
	TWeakPtr<class SUMGOutlinerWidgets> GetWidgetsView();
	TWeakPtr<class SUMGOutlinerDetails> GetDetailsView();
	TWeakPtr<class SUMGOutlinerAnimations> GetAnimationsView();

	bool IsWidgetsTabForeground() const;
};
