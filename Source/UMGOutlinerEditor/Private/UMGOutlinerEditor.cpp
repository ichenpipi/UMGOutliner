// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#include "UMGOutlinerEditor.h"

#include "Editor.h"
#include "Editor/Transactor.h"
#include "Framework/Docking/TabManager.h"
#include "Misc/MessageDialog.h"
#include "Misc/UMGOutlinerUtils.h"
#include "Modules/ModuleManager.h"
#include "Runtime/Launch/Resources/Version.h"
#include "ToolMenus.h"
#include "UMGStyle.h"
#include "Editor/WorkspaceMenuStructure/Public/WorkspaceMenuStructure.h"
#include "Editor/WorkspaceMenuStructure/Public/WorkspaceMenuStructureModule.h"
#include "UMGOutlinerStyle.h"
#include "UMGOutlinerCommands.h"
#include "UMGOutlinerWidgets.h"
#include "UMGOutlinerDetails.h"
#include "UMGOutlinerAnimations.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "UMGOutlinerEditorModule"

void FUMGOutlinerEditorModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module

	FUMGOutlinerStyle::Initialize();
	FUMGOutlinerStyle::ReloadTextures();

	FUMGOutlinerCommands::Register();

	RegisterTabs();

	RegisterToolBarMenu();

	// 监听编辑器关闭与 PIE 结束事件
	FEditorDelegates::OnShutdownPostPackagesSaved.AddRaw(this, &FUMGOutlinerEditorModule::OnEditorClose);
	FEditorDelegates::EndPIE.AddRaw(this, &FUMGOutlinerEditorModule::OnEndPIE);
}

void FUMGOutlinerEditorModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.

	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);

	FUMGOutlinerStyle::Shutdown();

	FUMGOutlinerCommands::Unregister();

	UnregisterTabs();

	// 取消编辑器事件监听
	FEditorDelegates::OnShutdownPostPackagesSaved.RemoveAll(this);
	FEditorDelegates::EndPIE.RemoveAll(this);
}

void FUMGOutlinerEditorModule::RegisterTabs()
{
	const TSharedRef<FWorkspaceItem>& MenuGroup = WorkspaceMenu::GetMenuStructure().GetToolsCategory();
	FGlobalTabmanager::Get()
		->RegisterNomadTabSpawner(
			UMGOutlinerWidgetsTabName,
			FOnSpawnTab::CreateRaw(this, &FUMGOutlinerEditorModule::OnSpawnWidgetsTab)
		)
		.SetDisplayName(LOCTEXT("UMGOutlinerWidgets", "UMG Outliner"))
		.SetMenuType(ETabSpawnerMenuType::Enabled)
		.SetGroup(MenuGroup)
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.Tabs.Outliner"));
	FGlobalTabmanager::Get()
		->RegisterNomadTabSpawner(
			UMGOutlinerDetailsTabName,
			FOnSpawnTab::CreateRaw(this, &FUMGOutlinerEditorModule::OnSpawnDetailsTab)
		)
		.SetDisplayName(LOCTEXT("UMGOutlinerDetails", "UMG Details"))
		.SetMenuType(ETabSpawnerMenuType::Enabled)
		.SetGroup(MenuGroup)
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.Tabs.Details"));
	FGlobalTabmanager::Get()->
		RegisterNomadTabSpawner(
			UMGOutlinerAnimationsTabName,
			FOnSpawnTab::CreateRaw(this, &FUMGOutlinerEditorModule::OnSpawnAnimationsTab)
		)
		.SetDisplayName(LOCTEXT("UMGOutlinerAnimations", "UMG Animations"))
		.SetMenuType(ETabSpawnerMenuType::Enabled)
		.SetGroup(MenuGroup)
		.SetIcon(FSlateIcon(FUMGStyle::GetStyleSetName(), "Animations.TabIcon"));
}

void FUMGOutlinerEditorModule::UnregisterTabs()
{
	FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(UMGOutlinerWidgetsTabName);
	FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(UMGOutlinerDetailsTabName);
	FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(UMGOutlinerAnimationsTabName);
}

TSharedRef<class SDockTab> FUMGOutlinerEditorModule::OnSpawnWidgetsTab(const class FSpawnTabArgs& SpawnTabArgs)
{
	TSharedRef<SDockTab> DockTab = SAssignNew(WidgetsTabPtr, SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SAssignNew(WidgetsViewPtr, SUMGOutlinerWidgets)
		];
	DockTab->SetOnTabClosed(
		SDockTab::FOnTabClosedCallback::CreateRaw(this, &FUMGOutlinerEditorModule::OnWidgetsTabClosed)
	);
	return DockTab;
}

TSharedRef<class SDockTab> FUMGOutlinerEditorModule::OnSpawnDetailsTab(const class FSpawnTabArgs& SpawnTabArgs)
{
	TSharedRef<SDockTab> DockTab = SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SAssignNew(DetailsViewPtr, SUMGOutlinerDetails)
		];
	DockTab->SetOnTabClosed(
		SDockTab::FOnTabClosedCallback::CreateRaw(this, &FUMGOutlinerEditorModule::OnDetailsTabClosed)
	);
	return DockTab;
}

TSharedRef<class SDockTab> FUMGOutlinerEditorModule::OnSpawnAnimationsTab(const class FSpawnTabArgs& SpawnTabArgs)
{
	TSharedRef<SDockTab> DockTab = SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SAssignNew(AnimationsViewPtr, SUMGOutlinerAnimations)
		];
	DockTab->SetOnTabClosed(
		SDockTab::FOnTabClosedCallback::CreateRaw(this, &FUMGOutlinerEditorModule::OnAnimationsTabClosed)
	);
	return DockTab;
}

void FUMGOutlinerEditorModule::OnEditorClose()
{
	if (AnimationsViewPtr.IsValid())
	{
		AnimationsViewPtr.Pin()->Dispose();
	}
}

void FUMGOutlinerEditorModule::OnEndPIE(const bool bIsSimulating)
{
	if (!GEditor || !GEditor->Trans)
	{
		return;
	}

	// 兜底检查全局事务队列中是否仍残留归属 PIE 运行时的对象（如未经过 Details NotifyHook 的自定义编辑）
	TArray<UObject*> TransactionObjects;
	const int32 QueueLength = GEditor->Trans->GetQueueLength();
	for (int32 Index = 0; Index < QueueLength; ++Index)
	{
		const FTransaction* Transaction = GEditor->Trans->GetTransaction(Index);
		if (!Transaction)
		{
			continue;
		}

		TransactionObjects.Reset();
		Transaction->GetTransactionObjects(TransactionObjects);
		for (const UObject* Object : TransactionObjects)
		{
			if (FUMGOutlinerUtils::IsPIEObject(Object))
			{
				// 在引擎执行 PIE GC 泄漏检查前清空事务缓冲，避免强引用阻止 GameInstance 回收
				GEditor->ResetTransaction(
					LOCTEXT("TransactionContainedPIEWidget", "A PIE widget was in the transaction buffer and had to be cleared")
				);
				return;
			}
		}
	}
}

void FUMGOutlinerEditorModule::OnWidgetsTabClosed(TSharedRef<SDockTab> Tab)
{
	if (DetailsViewPtr.IsValid())
	{
		DetailsViewPtr.Pin()->SetWidget(nullptr);
	}
	if (AnimationsViewPtr.IsValid())
	{
		AnimationsViewPtr.Pin()->SetUserWidget(nullptr);
	}
	WidgetsViewPtr.Reset();
	WidgetsTabPtr.Reset();
}

void FUMGOutlinerEditorModule::OnDetailsTabClosed(TSharedRef<SDockTab> Tab)
{
	DetailsViewPtr.Reset();
}

void FUMGOutlinerEditorModule::OnAnimationsTabClosed(TSharedRef<SDockTab> Tab)
{
	if (AnimationsViewPtr.IsValid())
	{
		AnimationsViewPtr.Pin()->Dispose();
	}
	AnimationsViewPtr.Reset();
}

void FUMGOutlinerEditorModule::RegisterToolBarMenu()
{
#if ENGINE_MAJOR_VERSION >= 5
	UToolMenu* ToolMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar");
#else
	UToolMenu* ToolMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar");
#endif
	if (ToolMenu)
	{
		FToolMenuSection& Section = ToolMenu->FindOrAddSection("UMGOutliner");
		Section.AddEntry(
			FToolMenuEntry::InitComboButton(
				"UMGOutliner",
				FUIAction(),
				FNewToolMenuChoice(FNewToolMenuDelegate::CreateRaw(this, &FUMGOutlinerEditorModule::PopulateToolBarMenu)),
				LOCTEXT("UMGOutlinerToolBarMenu", "UMG Outliner"),
				LOCTEXT("UMGOutlinerToolBarMenuToolTip", "UMG Outliner"),
				FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.Tabs.Outliner")
			)
		);
	}
}

void FUMGOutlinerEditorModule::PopulateToolBarMenu(UToolMenu* InMenu)
{
	FToolMenuSection& Section = InMenu->AddSection("UMGOutliner");
	// Widgets
	Section.AddMenuEntry(
		"UMGOutlinerWidgets",
		LOCTEXT("UMGOutlinerWidgets", "UMG Outliner"),
		LOCTEXT("UMGOutlinerWidgetsToolTip", "Open the Widgets tab."),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.Tabs.Outliner"),
		FUIAction(
			FExecuteAction::CreateLambda([&]()
			{
				FGlobalTabmanager::Get()->TryInvokeTab(UMGOutlinerWidgetsTabName);
			})
		),
		EUserInterfaceActionType::Button,
		NAME_None
	);
	// Details
	Section.AddMenuEntry(
		"UMGOutlinerDetails",
		LOCTEXT("UMGOutlinerDetails", "UMG Details"),
		LOCTEXT("UMGOutlinerDetailsToolTip", "Open the Details tab."),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.Tabs.Details"),
		FUIAction(
			FExecuteAction::CreateLambda([&]()
			{
				FGlobalTabmanager::Get()->TryInvokeTab(UMGOutlinerDetailsTabName);
			})
		),
		EUserInterfaceActionType::Button,
		NAME_None
	);
	// Animations
	Section.AddMenuEntry(
		"UMGOutlinerAnimations",
		LOCTEXT("UMGOutlinerAnimations", "UMG Animations"),
		LOCTEXT("UMGOutlinerAnimationsToolTip", "Open the Animations tab."),
		FSlateIcon(FUMGStyle::GetStyleSetName(), "Animations.TabIcon"),
		FUIAction(
			FExecuteAction::CreateLambda([&]()
			{
				FGlobalTabmanager::Get()->TryInvokeTab(UMGOutlinerAnimationsTabName);
			})
		),
		EUserInterfaceActionType::Button,
		NAME_None
	);
}

TWeakPtr<class SUMGOutlinerWidgets> FUMGOutlinerEditorModule::GetWidgetsView()
{
	return WidgetsViewPtr;
}

TWeakPtr<class SUMGOutlinerDetails> FUMGOutlinerEditorModule::GetDetailsView()
{
	return DetailsViewPtr;
}

TWeakPtr<class SUMGOutlinerAnimations> FUMGOutlinerEditorModule::GetAnimationsView()
{
	return AnimationsViewPtr;
}

bool FUMGOutlinerEditorModule::IsWidgetsTabForeground() const
{
	if (WidgetsTabPtr.IsValid())
	{
		return WidgetsTabPtr.Pin()->IsForeground();
	}
	return false;
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FUMGOutlinerEditorModule, UMGOutlinerEditor)
