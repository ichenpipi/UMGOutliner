// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#include "UMGOutlinerUtils.h"

#include "ContentBrowserModule.h"
#include "IContentBrowserSingleton.h"
#include "WidgetBlueprint.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/ContentWidget.h"
#include "Components/PanelWidget.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Layout/WidgetPath.h"
#include "Slate/SGameLayerManager.h"
#include "Types/ReflectionMetadata.h"
#include "UObject/Package.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Notifications/SNotificationList.h"

#define LOCTEXT_NAMESPACE "UMGOutlinerEditorModule"

#pragma region Widget

FString FUMGOutlinerUtils::GetWidgetPath(const UWidget* Widget, const bool bForward)
{
	// Reusable string builder
	static TStringBuilder<512> Path;
	Path.Reset();

	// It will be much faster if we don't need the forward path
	if (!bForward)
	{
		// Get widget path
		const UWidget* Current = Widget;
		while (Current)
		{
			// Get the UMG name
			Path.Append(Current->GetName());
			Path.Append(TEXT("/"));
			// Keep going up, stop there if no more parent
			Current = Current->GetParent();
		}
		Path.RemoveAt(0, 1);
		return Path.ToString();
	}

	// Reusable string array
	static TArray<FString> Names;
	Names.Reset();
	// Get widget path names
	const UWidget* Current = Widget;
	while (Current)
	{
		// Get the UMG name
		Names.Add(Current->GetName());
		// Keep going up, stop there if no more parent
		Current = Current->GetParent();
	}
	// Merge names into a path
	for (int i = Names.Num() - 1; i >= 0; --i)
	{
		Path.Append(TEXT("/"));
		Path.Append(Names[i]);
	}
	return Path.ToString();
}

FString FUMGOutlinerUtils::GetWidgetsTextTree(const TArray<TWeakObjectPtr<UWidget>>& Widgets)
{
	FString Result;
	Result.Reserve(4096);

	TSet<UWidget*> Visited;
	TArray<bool> HasSibling;
	auto AppendLine = [&](UWidget* Widget, const int32 Depth, const bool bIsLast)
	{
		if (!Widget || Visited.Contains(Widget))
		{
			return;
		}
		Visited.Add(Widget);

		while (HasSibling.Num() <= Depth)
		{
			HasSibling.Add(false);
		}

		FString Prefix;
		for (int32 Level = 1; Level <= Depth - 1; ++Level)
		{
			Prefix += (HasSibling.IsValidIndex(Level) && HasSibling[Level]) ? TEXT("│   ") : TEXT("    ");
		}
		Prefix += bIsLast ? TEXT("└── ") : TEXT("├── ");

		const FString Name = Widget->GetName();
		const FString ClassName = Widget->GetClass() ? Widget->GetClass()->GetName() : TEXT("<None>");
		const FString Visibility = StaticEnum<ESlateVisibility>()->GetNameStringByValue(static_cast<int64>(Widget->GetVisibility()));
		const float RenderOpacity = Widget->GetRenderOpacity();
		Result += Prefix + FString::Printf(TEXT("%s [%s] (%s, %.2f)\n"), *Name, *ClassName, *Visibility, RenderOpacity);
	};

	auto GatherChildWidgets = [](UWidget* Widget, TArray<UWidget*>& OutChildren)
	{
		if (!Widget)
		{
			return;
		}

		if (const UPanelWidget* PanelWidget = Cast<UPanelWidget>(Widget))
		{
			for (int32 i = 0; i < PanelWidget->GetChildrenCount(); ++i)
			{
				if (UWidget* Child = PanelWidget->GetChildAt(i))
				{
					OutChildren.Add(Child);
				}
			}
			return;
		}

		if (const UContentWidget* ContentWidget = Cast<UContentWidget>(Widget))
		{
			if (UWidget* Child = ContentWidget->GetContent())
			{
				OutChildren.Add(Child);
			}
			return;
		}

		if (const UUserWidget* UserWidget = Cast<UUserWidget>(Widget))
		{
			if (UserWidget->WidgetTree && UserWidget->WidgetTree->RootWidget)
			{
				OutChildren.Add(UserWidget->WidgetTree->RootWidget);
			}
		}
	};

	TFunction<void(UWidget*, int32, bool)> Walk = [&](UWidget* Widget, const int32 Depth, const bool bIsLast)
	{
		AppendLine(Widget, Depth, bIsLast);

		TArray<UWidget*> Children;
		GatherChildWidgets(Widget, Children);

		int32 LastValidIndex = INDEX_NONE;
		for (int32 i = 0; i < Children.Num(); ++i)
		{
			if (Children[i])
			{
				LastValidIndex = i;
			}
		}

		for (int32 i = 0; i < Children.Num(); ++i)
		{
			UWidget* Child = Children[i];
			if (!Child)
			{
				continue;
			}
			HasSibling.SetNum(FMath::Max(HasSibling.Num(), Depth + 2));
			HasSibling[Depth + 1] = (i != LastValidIndex);
			Walk(Child, Depth + 1, i == LastValidIndex);
		}
	};

	const int32 LastIndex = Widgets.Num() - 1;
	for (int32 i = 0; i < Widgets.Num(); ++i)
	{
		if (!Widgets[i].IsValid())
		{
			continue;
		}
		Walk(Widgets[i].Get(), 1, i == LastIndex);
	}

	return Result;
}

UWidget* FUMGOutlinerUtils::GetSourceWidget(const SWidget* InWidget)
{
	const TSharedPtr<FReflectionMetaData>& ReflectionMetaData = InWidget->GetMetaData<FReflectionMetaData>();
	if (ReflectionMetaData.IsValid())
	{
		if (UWidget* Widget = Cast<UWidget>(ReflectionMetaData->SourceObject.Get()))
		{
			return Widget;
		}
	}
	return nullptr;
}

UWidget* FUMGOutlinerUtils::GetLeafMostSourceWidget(const FWidgetPath& InWidgetPath)
{
	const FArrangedChildren& Widgets = InWidgetPath.Widgets;
	for (int32 i = Widgets.Num() - 1; i >= 0; --i)
	{
		if (UWidget* UMGWidget = GetSourceWidget(Widgets[i].GetWidgetPtr()))
		{
			return UMGWidget;
		}
	}
	return nullptr;
}

#pragma endregion Widget

#pragma region UserWidget

UUserWidget* FUMGOutlinerUtils::GetSourceUserWidget(const SWidget* InWidget)
{
	const TSharedPtr<FReflectionMetaData>& ReflectionMetaData = InWidget->GetMetaData<FReflectionMetaData>();
	if (ReflectionMetaData.IsValid() && ReflectionMetaData->SourceObject.IsValid())
	{
		const TWeakObjectPtr<UUserWidget> UserWidget = Cast<UUserWidget>(
			ReflectionMetaData->SourceObject.Get()
		);
		return UserWidget.Get();
	}
	return nullptr;
}

UUserWidget* FUMGOutlinerUtils::GetParentUserWidget(const UWidget* InWidget)
{
	if (!InWidget)
	{
		return nullptr;
	}

	if (const UWidgetTree* WidgetTree = Cast<UWidgetTree>(InWidget->GetOuter()))
	{
		return Cast<UUserWidget>(WidgetTree->GetOuter());
	}

	// TSharedPtr<SWidget> Current = InWidget->TakeWidget()->GetParentWidget();
	// while (Current.IsValid())
	// {
	// 	if (UWidget* Widget = GetSourceWidget(Current.Get()))
	// 	{
	// 		if (UUserWidget* UserWidget = Cast<UUserWidget>(Widget))
	// 		{
	// 			return UserWidget;
	// 		}
	// 	}
	// 	Current = Current->GetParentWidget();
	// }

	return nullptr;
}

void FUMGOutlinerUtils::GetUserWidgetAnimations(const UUserWidget* InUserWidget, OUT TArray<TObjectPtr<UWidgetAnimation>>& OutWidgetAnimations)
{
	if (!InUserWidget)
	{
		return;
	}
	if (const UWidgetBlueprintGeneratedClass* WidgetBlueprintGeneratedClass = Cast<UWidgetBlueprintGeneratedClass>(InUserWidget->GetClass()))
	{
		if (const UWidgetBlueprint* WidgetBlueprint = Cast<UWidgetBlueprint>(WidgetBlueprintGeneratedClass->ClassGeneratedBy))
		{
			for (TObjectPtr<UWidgetAnimation> WidgetAnimation : WidgetBlueprint->Animations)
			{
				OutWidgetAnimations.Add(WidgetAnimation);
			}
		}
	}
}

bool FUMGOutlinerUtils::IsStaticUserWidget(const UUserWidget* InUserWidget)
{
	if (!InUserWidget)
	{
		return false;
	}
	if (const UObject* Outer = InUserWidget->GetOuter())
	{
		return Outer->IsA<UWidgetTree>();
	}
	return false;
}

#pragma endregion UserWidget

#pragma region Editor

void FUMGOutlinerUtils::AddNotification(const FText& Text)
{
	FNotificationInfo Info(LOCTEXT("UMGOutliner", "UMG Outliner"));
	Info.SubText = Text;
	Info.ExpireDuration = 2.0f;
	Info.bUseLargeFont = true;
	Info.WidthOverride = 500.0f;
	FSlateNotificationManager::Get().AddNotification(Info);
}

void FUMGOutlinerUtils::ShowAssetInContentBrowser(FAssetData AssetData)
{
	const FContentBrowserModule& ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>(
		"ContentBrowser"
	);
	ContentBrowserModule.Get().SyncBrowserToAssets({AssetData});
}

#pragma endregion Editor

#pragma region LexToString

const TCHAR* FUMGOutlinerUtils::LexToString(const ESlateVisibility Visibility)
{
	switch (Visibility)
	{
	case ESlateVisibility::Hidden:
		return TEXT("Hidden");
	case ESlateVisibility::Visible:
		return TEXT("Visible");
	case ESlateVisibility::Collapsed:
		return TEXT("Collapsed");
	case ESlateVisibility::HitTestInvisible:
		return TEXT("HitTestInvisible");
	case ESlateVisibility::SelfHitTestInvisible:
		return TEXT("SelfHitTestInvisible");
	}
	return TEXT("");
}

const TCHAR* FUMGOutlinerUtils::LexToString(const EWidgetClipping Clipping)
{
	switch (Clipping)
	{
	case EWidgetClipping::Inherit:
		return TEXT("Inherit");
	case EWidgetClipping::ClipToBounds:
		return TEXT("ClipToBounds");
	case EWidgetClipping::ClipToBoundsWithoutIntersecting:
		return TEXT("ClipToBoundsWithoutIntersecting");
	case EWidgetClipping::ClipToBoundsAlways:
		return TEXT("ClipToBoundsAlways");
	case EWidgetClipping::OnDemand:
		return TEXT("OnDemand");
	}
	return TEXT("");
}

const TCHAR* FUMGOutlinerUtils::LexToString(const EFlowDirectionPreference FlowDirectionPreference)
{
	switch (FlowDirectionPreference)
	{
	case EFlowDirectionPreference::Inherit:
		return TEXT("Inherit");
	case EFlowDirectionPreference::Culture:
		return TEXT("Culture");
	case EFlowDirectionPreference::LeftToRight:
		return TEXT("LeftToRight");
	case EFlowDirectionPreference::RightToLeft:
		return TEXT("RightToLeft");
	}
	return TEXT("");
}

#pragma endregion LexToString

#pragma region General

UWorld* FUMGOutlinerUtils::GetGameWorld(const int32 WorldIndex)
{
	if (GEditor)
	{
		if (FWorldContext* WorldContext = GEditor->GetPIEWorldContext(WorldIndex))
		{
			return WorldContext->World();
		}

		return nullptr;
	}

	return GWorld;
}

#pragma endregion General

#pragma region WidgetComponent

SCompoundWidget* FUMGOutlinerUtils::GetWorldWidgetScreenLayer(const int32 WorldIndex)
{
	// 获取世界实例
	const UWorld* World = GetGameWorld(WorldIndex);
	if (!World)
	{
		return nullptr;
	}

	// 路径：SViewport/SGameLayerManager/SPlayerLayer/SWorldWidgetScreenLayer
	if (const UGameViewportClient* ViewportClient = World->GetGameViewport())
	{
		IGameLayerManager* IGameLayerManager = ViewportClient->GetGameLayerManager().Get();
		const APlayerController* PlayerController = World->GetFirstPlayerController();
		const TSharedPtr<IGameLayer> WidgetComponentScreenLayer = IGameLayerManager->FindLayerForPlayer(PlayerController->GetLocalPlayer(), TEXT("WidgetComponentScreenLayer"));
		if (WidgetComponentScreenLayer.IsValid())
		{
			if (SCompoundWidget* WorldWidgetScreenLayer = static_cast<SCompoundWidget*>(&WidgetComponentScreenLayer->AsWidget().Get()))
			{
				if (WorldWidgetScreenLayer->GetType() == TEXT("SWorldWidgetScreenLayer"))
				{
					return WorldWidgetScreenLayer;
				}
			}
		}
	}

	return nullptr;
}

void FUMGOutlinerUtils::GetRootUserWidgetsUnderWorldWidgetScreenLayer(const int32 WorldIndex, OUT TArray<UUserWidget*>& OutUserWidgets)
{
	// 收集ScreenSpace的WidgetComponent的UMG控件
	// 路径：SViewport/SGameLayerManager/SPlayerLayer/SWorldWidgetScreenLayer/ConstraintCanvas/Box/SObjectWidget
	if (SCompoundWidget* WorldWidgetScreenLayer = GetWorldWidgetScreenLayer(WorldIndex))
	{
		if (WorldWidgetScreenLayer->GetChildren()->Num() > 0)
		{
			const TSharedRef<SWidget> ChildWidget = WorldWidgetScreenLayer->GetChildren()->GetChildAt(0);
			if (SConstraintCanvas* ConstraintCanvas = static_cast<SConstraintCanvas*>(&ChildWidget.Get()))
			{
				FChildren* Children = ConstraintCanvas->GetChildren();
				for (int32 i = 0; i < Children->Num(); ++i)
				{
					const TSharedRef<SWidget>& Box = Children->GetChildAt(i);
					if (Box->GetType() == TEXT("SBox") && Box->GetChildren()->Num() > 0)
					{
						const TSharedRef<SWidget> ObjectWidget = Box->GetChildren()->GetChildAt(0);
						if (UUserWidget* UserWidget = FUMGOutlinerUtils::GetSourceUserWidget(&ObjectWidget.Get()))
						{
							OutUserWidgets.Add(UserWidget);
						}
					}
				}
			}
		}
	}
}

#pragma endregion WidgetComponent

#pragma region PIE

bool FUMGOutlinerUtils::IsPIEObject(const UObject* InObject)
{
	if (!InObject)
	{
		return false;
	}

	// 优先检查对象所在包的 PIE 标记
	if (const UPackage* OutermostPackage = InObject->GetOutermost())
	{
		if (OutermostPackage->HasAnyPackageFlags(PKG_PlayInEditor))
		{
			return true;
		}
	}

	// 检查对象关联的世界是否为 PIE 世界
	if (const UWorld* World = InObject->GetWorld())
	{
		if (World->IsPlayInEditor())
		{
			return true;
		}
	}

	// 运行时 UMG 控件挂在 /Engine/Transient 下的 GameInstance 中，需沿 Outer 链继续判断
	const UGameInstance* GameInstance = Cast<UGameInstance>(InObject);
	if (!GameInstance)
	{
		GameInstance = InObject->GetTypedOuter<UGameInstance>();
	}

	if (GameInstance)
	{
		const FWorldContext* WorldContext = GameInstance->GetWorldContext();
		if (WorldContext && WorldContext->WorldType == EWorldType::PIE)
		{
			return true;
		}
	}

	return false;
}

#pragma endregion PIE

#pragma region CommandLine

bool FUMGOutlinerUtils::IsCommandAvailable(const FString& Command)
{
	// 退出码（0：成功，命令存在，非0：失败，命令不存在）
	int32 ReturnCode = -1;
#if PLATFORM_WINDOWS
	// /c：执行命令并退出
	// /q：静默模式，不输出内容
	const FString Params = FString::Printf(TEXT("/c where /q %s"), *Command);
	FPlatformProcess::ExecProcess(TEXT("cmd.exe"), *Params, &ReturnCode, nullptr, nullptr);
#elif PLATFORM_MAC
	// TODO
#endif
	return ReturnCode == 0;
}

#pragma endregion CommandLine

#pragma region OpenFile

void FUMGOutlinerUtils::OpenFileWithVisualStudioCode(const FString& FilePath)
{
	if (!FPaths::FileExists(FilePath))
	{
		AddNotification(FText::Format(LOCTEXT("FileNotExist", "File not exist!\n{0}"), FText::FromString(FilePath)));
		return;
	}

#if PLATFORM_WINDOWS
	AddNotification(FText::Format(LOCTEXT("OpeningFile", "Opening file...\n{0}"), FText::FromString(FilePath)));
	// -r（--reuse-window）：强制在已有窗口（匹配工作区）中打开文件
	const FString Params = FString::Printf(TEXT("/c code -r \"%s\""), *FilePath);
	FPlatformProcess::CreateProc(TEXT("cmd.exe"), *Params, true, false, false, nullptr, 0, nullptr, nullptr);
#elif PLATFORM_MAC
	// TODO 待实现
	AddNotification(LOCTEXT("PlatformNotSupported", "Platform not supported!"));
#endif
}

void FUMGOutlinerUtils::OpenFileWithJetBrainsRider(const FString& FilePath)
{
	if (!FPaths::FileExists(FilePath))
	{
		AddNotification(FText::Format(LOCTEXT("FileNotExist", "File not exist!\n{0}"), FText::FromString(FilePath)));
		return;
	}

#if PLATFORM_WINDOWS
	AddNotification(FText::Format(LOCTEXT("OpeningFile", "Opening file...\n{0}"), FText::FromString(FilePath)));
	const FString Params = FString::Printf(TEXT("/c rider64 \"%s\""), *FilePath);
	FPlatformProcess::CreateProc(TEXT("cmd.exe"), *Params, true, false, false, nullptr, 0, nullptr, nullptr);
#elif PLATFORM_MAC
	// TODO 待实现
	AddNotification(LOCTEXT("PlatformNotSupported", "Platform not supported!"));
#endif
}

#pragma endregion OpenFile

#undef LOCTEXT_NAMESPACE
