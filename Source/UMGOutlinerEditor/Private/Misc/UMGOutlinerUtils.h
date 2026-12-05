// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#pragma once

#include "Animation/WidgetAnimation.h"
#include "Components/Widget.h"

class SCompoundWidget;

/**
 * UMGOutliner工具类
 */
class FUMGOutlinerUtils
{
public:
	/**
	 * 获取UMG控件路径
	 * @param Widget 
	 * @param bForward 
	 */
	static FString GetWidgetPath(const UWidget* Widget, bool bForward);

	/**
	 * 获取UMG控件文本树
	 * @param Widgets
	 */
	static FString GetWidgetsTextTree(const TArray<TWeakObjectPtr<UWidget>>& Widgets);

	/**
	 * 获取源UMG控件
	 * @param InWidget 
	 */
	static UWidget* GetSourceWidget(const SWidget* InWidget);

	/**
	 * 获取最上层的源UMG控件
	 * @param InWidgetPath 
	 */
	static UWidget* GetLeafMostSourceWidget(const FWidgetPath& InWidgetPath);

	/**
	 * 获取源UMG用户控件
	 * @param InWidget 
	 */
	static UUserWidget* GetSourceUserWidget(const SWidget* InWidget);

	/**
	 * 获取父路径上最近的UMG用户控件
	 * @param InWidget 
	 */
	static UUserWidget* GetParentUserWidget(const UWidget* InWidget);

	/**
	 * 获取UMG用户控件的动画
	 * @param InUserWidget 
	 * @param OutWidgetAnimations 
	 */
	static void GetUserWidgetAnimations(const UUserWidget* InUserWidget, OUT TArray<TObjectPtr<UWidgetAnimation>>& OutWidgetAnimations);

	/**
	 * 判断是否为静态挂载在用户控件蓝图下的子用户控件
	 * @param InUserWidget 
	 */
	static bool IsStaticUserWidget(const UUserWidget* InUserWidget);

	/**
	 * 添加编辑器通知
	 * @param Text 
	 */
	static void AddNotification(const FText& Text);

	/**
	 * 在内容浏览器显示资产
	 * @param AssetData 
	 */
	static void ShowAssetInContentBrowser(FAssetData AssetData);

	/**
	 * 将ESlateVisibility转换为字符串
	 * @param Visibility 
	 */
	static const TCHAR* LexToString(const ESlateVisibility Visibility);

	/**
	 * 将EWidgetClipping转换为字符串
	 * @param Clipping 
	 */
	static const TCHAR* LexToString(const EWidgetClipping Clipping);

	/**
	 * 将EFlowDirectionPreference转换为字符串
	 * @param FlowDirectionPreference 
	 */
	static const TCHAR* LexToString(const EFlowDirectionPreference FlowDirectionPreference);

	/**
	 * 获取游戏世界对象实例
	 * @param WorldIndex 
	 */
	static UWorld* GetGameWorld(int32 WorldIndex = 0);

	/**
	 * 判断对象是否归属 PIE 运行时环境
	 * @param InObject 待检查的对象，允许为空
	 * @return 属于 PIE 包、PIE 世界或 PIE GameInstance 时返回 true
	 */
	static bool IsPIEObject(const UObject* InObject);

	/**
	 * 获取屏幕空间控件层
	 * @param WorldIndex
	 */
	static SCompoundWidget* GetWorldWidgetScreenLayer(const int32 WorldIndex);

	/**
     * 获取屏幕空间组件用户控件
     * @param WorldIndex
     * @param OutUserWidgets
     */
	static void GetRootUserWidgetsUnderWorldWidgetScreenLayer(const int32 WorldIndex, OUT TArray<UUserWidget*>& OutUserWidgets);

	/**
	 * 判断命令是否可用
	 * @param Command 
	 */
	static bool IsCommandAvailable(const FString& Command);

	/**
	 * 通过VisualStudioCode打开文件
	 * @param FilePath 
	 */
	static void OpenFileWithVisualStudioCode(const FString& FilePath);

	/**
	 * 通过JetBrainsRider打开文件
	 * @param FilePath 
	 */
	static void OpenFileWithJetBrainsRider(const FString& FilePath);
};
