// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#include "UMGOutlinerWidgetsTreeRow.h"

#include "Blueprint/UserWidget.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "EditorFontGlyphs.h"
#include "Widgets/Input/SCheckBox.h"
#include "Types/ReflectionMetadata.h"
#include "Widgets/Input/SHyperlink.h"
#include "Widgets/Layout/SSpacer.h"
#include "Editor/EditorEngine.h"
#include "Components/PanelWidget.h"
#include "Styling/SlateIconFinder.h"
#include "UMGOutlinerWidgets.h"
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Misc/UMGOutlinerUtils.h"
#include "Components/CanvasPanel.h"
#include "Components/EditableText.h"
#include "Components/EditableTextBox.h"
#include "Components/ListView.h"
#include "Components/MultiLineEditableText.h"
#include "Components/MultiLineEditableTextBox.h"
#include "Components/RichTextBlock.h"
#include "Components/TextBlock.h"
#include "Components/WidgetComponent.h"

#define LOCTEXT_NAMESPACE "UMGOutlinerEditorModule"

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#pragma region Utils

/**
 * 获取文本提取函数
 * @param InWidgetClass 控件类型
 * @return 文本提取函数
 */
const TFunction<FText(const UWidget*)>* GetTextExtractor(const UClass* InWidgetClass)
{
	// 使用函数指针表来提升性能
	static const TMap<UClass*, TFunction<FText(const UWidget*)>> TextExtractorMap = {
		{UTextBlock::StaticClass(), [](const UWidget* InWidget) { return Cast<UTextBlock>(InWidget)->GetText(); }},
		{URichTextBlock::StaticClass(), [](const UWidget* InWidget) { return Cast<URichTextBlock>(InWidget)->GetText(); }},
		{UEditableText::StaticClass(), [](const UWidget* InWidget) { return Cast<UEditableText>(InWidget)->GetText(); }},
		{UEditableTextBox::StaticClass(), [](const UWidget* InWidget) { return Cast<UEditableTextBox>(InWidget)->GetText(); }},
		{UMultiLineEditableText::StaticClass(), [](const UWidget* InWidget) { return Cast<UMultiLineEditableText>(InWidget)->GetText(); }},
		{UMultiLineEditableTextBox::StaticClass(), [](const UWidget* InWidget) { return Cast<UMultiLineEditableTextBox>(InWidget)->GetText(); }}
	};

	// 向上遍历类型树获取可用的文本提取函数
	for (const UClass* WidgetClass = InWidgetClass; WidgetClass; WidgetClass = WidgetClass->GetSuperClass())
	{
		if (const TFunction<FText(const UWidget*)>* TextExtractor = TextExtractorMap.Find(WidgetClass))
		{
			return TextExtractor;
		}
	}
	return nullptr;
}

#pragma endregion Utils

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#pragma region FUMGOutlinerWidgetsTreeItem

void FUMGOutlinerWidgetsTreeItem::Init(
	const TSharedPtr<FUMGOutlinerWidgetsTreeItem>& InParent,
	UWidget* InWidget, UWidgetComponent* InWidgetComponent,
	const TSet<TWeakObjectPtr<UWidget>>& InExpandedWidgetSet, OUT TArray<TWeakPtr<FUMGOutlinerWidgetsTreeItem>>& OutExpandedItemDataArray,
	const TSet<TWeakObjectPtr<UWidget>>& InSelectedWidgetSet, OUT TArray<TWeakPtr<FUMGOutlinerWidgetsTreeItem>>& OutSelectedItemDataArray,
	OUT FWidgetStatistics& OutWidgetStatistics
)
{
	if (!InWidget)
	{
		return;
	}

	// 弱引用父节点
	Parent = InParent;
	// 是否为根控件（没有父节点说明是根控件）
	bIsRootWidget = !InParent.IsValid();

	// 弱引用控件
	Widget = InWidget;
	WidgetComponent = InWidgetComponent;

	// 缓存控件名称
	WidgetName = FText::FromName(InWidget->GetFName());

	// 缓存控件类型
	bIsUserWidget = InWidget->IsA<UUserWidget>();
	bIsCanvasPanel = InWidget->IsA<UCanvasPanel>();

	// 是否为文本控件
	bIsTextWidget = (
		InWidget->IsA<UTextBlock>() || InWidget->IsA<URichTextBlock>() ||
		InWidget->IsA<UEditableText>() || InWidget->IsA<UEditableTextBox>() ||
		InWidget->IsA<UMultiLineEditableText>() || InWidget->IsA<UMultiLineEditableTextBox>()
	);

	// 统计
	FillWidgetStatistics(OutWidgetStatistics);

	// 恢复展开状态
	if (InExpandedWidgetSet.Contains(InWidget))
	{
		OutExpandedItemDataArray.Add(SharedThis(this));
	}
	// 恢复选中状态
	if (InSelectedWidgetSet.Contains(InWidget))
	{
		OutSelectedItemDataArray.Add(SharedThis(this));
		// 确保要把父节点都展开
		TSharedPtr<FUMGOutlinerWidgetsTreeItem> Current = Parent.Pin();
		while (Current.IsValid())
		{
			OutExpandedItemDataArray.Add(Current);
			Current = Current->Parent.Pin();
		}
	}

	// 遍历子控件
	const TSharedPtr<FUMGOutlinerWidgetsTreeItem> ShareThisPtr = SharedThis(this);
	if (const UPanelWidget* PanelWidget = Cast<UPanelWidget>(InWidget))
	{
		// 容器控件
		for (int32 i = 0; i < PanelWidget->GetChildrenCount(); ++i)
		{
			const TSharedPtr<FUMGOutlinerWidgetsTreeItem> Child = MakeShareable(new FUMGOutlinerWidgetsTreeItem());
			Child->Init(
				ShareThisPtr,
				PanelWidget->GetChildAt(i), InWidgetComponent,
				InExpandedWidgetSet, OutExpandedItemDataArray,
				InSelectedWidgetSet, OutSelectedItemDataArray,
				OutWidgetStatistics
			);
			Children.Add(Child);
		}
	}
	else if (const UUserWidget* UserWidget = Cast<UUserWidget>(InWidget))
	{
		// 用户控件
		const TSharedPtr<FUMGOutlinerWidgetsTreeItem> Child = MakeShareable(new FUMGOutlinerWidgetsTreeItem());
		Child->Init(
			ShareThisPtr,
			UserWidget->GetRootWidget(), InWidgetComponent,
			InExpandedWidgetSet, OutExpandedItemDataArray,
			InSelectedWidgetSet, OutSelectedItemDataArray,
			OutWidgetStatistics
		);
		Children.Add(Child);
	}
	else if (const UListView* ListView = Cast<UListView>(InWidget))
	{
		// 列表
		const TArray<UObject*>& ListItems = ListView->GetListItems();
		for (int32 i = 0; i < ListItems.Num(); ++i)
		{
			if (UUserWidget* EntryWidget = ListView->GetEntryWidgetFromItem(ListItems[i]))
			{
				const TSharedPtr<FUMGOutlinerWidgetsTreeItem> Child = MakeShareable(new FUMGOutlinerWidgetsTreeItem());
				Child->Init(
					ShareThisPtr,
					EntryWidget, InWidgetComponent,
					InExpandedWidgetSet, OutExpandedItemDataArray,
					InSelectedWidgetSet, OutSelectedItemDataArray,
					OutWidgetStatistics
				);
				Children.Add(Child);
			}
		}
	}
}

void FUMGOutlinerWidgetsTreeItem::GetFilteringStrings(OUT TArray<FString>& OutArray) const
{
	if (!Widget.IsValid())
	{
		return;
	}

	// 控件名称
	OutArray.Add(WidgetName.ToString());

	// 自定义名称
	if (!CustomDisplayName.IsEmpty())
	{
		OutArray.Add(CustomDisplayName.ToString());
	}

	// 文本
	if (bIsTextWidget)
	{
		if (const TFunction<FText(const UWidget*)>* TextExtractor = GetTextExtractor(Widget->GetClass()))
		{
			const FString TextContent = (*TextExtractor)(Widget.Get()).ToString();
			OutArray.Add(FString::Printf(TEXT("\"%s\""), *TextContent));
		}
	}
}

void FUMGOutlinerWidgetsTreeItem::GetChildren(OUT TArray<TSharedPtr<FUMGOutlinerWidgetsTreeItem>>& OutChildren) const
{
	if (!Widget.IsValid())
	{
		return;
	}
	OutChildren.Append(Children);
}

int FUMGOutlinerWidgetsTreeItem::GetChildrenNum() const
{
	if (!Widget.IsValid())
	{
		return 0;
	}
	return Children.Num();
}

int FUMGOutlinerWidgetsTreeItem::GetVisibleChildrenNum() const
{
	int Num = 0;
	for (const TSharedPtr<FUMGOutlinerWidgetsTreeItem>& Child : Children)
	{
		if (Child->IsWidgetVisible())
		{
			Num++;
		}
	}
	return Num;
}

FString FUMGOutlinerWidgetsTreeItem::GetWidgetName() const
{
	if (Widget.IsValid())
	{
		return Widget->GetName();
	}
	return TEXT("");
}

FString FUMGOutlinerWidgetsTreeItem::GetWidgetClassName() const
{
	if (Widget.IsValid())
	{
		return Widget->GetClass()->GetName();
	}
	return TEXT("");
}

bool FUMGOutlinerWidgetsTreeItem::IsWidgetVisible() const
{
	if (Widget.IsValid())
	{
		return Widget->IsVisible();
	}
	return false;
}

bool FUMGOutlinerWidgetsTreeItem::IsWidgetVolatile() const
{
	if (Widget.IsValid())
	{
		return Widget->TakeWidget()->IsVolatile();
	}
	return false;
}

void FUMGOutlinerWidgetsTreeItem::GetWidgetStatistics(OUT FWidgetStatistics& OutWidgetStatistics) const
{
	if (!Widget.IsValid())
	{
		return;
	}
	// 自身
	FillWidgetStatistics(OutWidgetStatistics);
	// 子控件
	for (const TSharedPtr<FUMGOutlinerWidgetsTreeItem>& Child : Children)
	{
		Child->GetWidgetStatistics(OutWidgetStatistics);
	}
}

void FUMGOutlinerWidgetsTreeItem::GetWidgetStatistics(OUT FWidgetStatistics& OutWidgetStatistics, const bool bOnlyVisibleInHierarchy) const
{
	if (!Widget.IsValid())
	{
		return;
	}
	if (!bOnlyVisibleInHierarchy || Widget->IsVisible())
	{
		// 自身
		FillWidgetStatistics(OutWidgetStatistics);
		// 子控件
		for (const TSharedPtr<FUMGOutlinerWidgetsTreeItem>& Child : Children)
		{
			Child->GetWidgetStatistics(OutWidgetStatistics, bOnlyVisibleInHierarchy);
		}
	}
}

bool FUMGOutlinerWidgetsTreeItem::HasAssetData() const
{
	if (IsUserWidget() && Widget.IsValid())
	{
		return true;
	}
	return false;
}

FAssetData FUMGOutlinerWidgetsTreeItem::GetAssetData() const
{
	if (bIsUserWidget && Widget.IsValid())
	{
		if (const UWidgetBlueprintGeneratedClass* WidgetBlueprintGeneratedClass = Cast<UWidgetBlueprintGeneratedClass>(Widget->GetClass()))
		{
			if (const UWidgetBlueprint* WidgetBlueprint = Cast<UWidgetBlueprint>(WidgetBlueprintGeneratedClass->ClassGeneratedBy))
			{
				return FAssetData(WidgetBlueprint);
			}
		}
	}
	return FAssetData();
}

FString FUMGOutlinerWidgetsTreeItem::GetAssetName() const
{
	if (bIsUserWidget && Widget.IsValid())
	{
		if (const UWidgetBlueprintGeneratedClass* WidgetBlueprintGeneratedClass = Cast<UWidgetBlueprintGeneratedClass>(Widget->GetClass()))
		{
			if (const UWidgetBlueprint* WidgetBlueprint = Cast<UWidgetBlueprint>(WidgetBlueprintGeneratedClass->ClassGeneratedBy))
			{
				return WidgetBlueprint->GetFriendlyName();
			}
		}
	}
	return FString();
}

void FUMGOutlinerWidgetsTreeItem::FillWidgetStatistics(OUT FWidgetStatistics& OutWidgetStatistics) const
{
	// 控件计数
	OutWidgetStatistics.WidgetNum += 1;
	// 根控件计数
	if (bIsRootWidget)
	{
		OutWidgetStatistics.RootWidgetNum += 1;
	}
	// 控件类型计数
	if (bIsUserWidget)
	{
		OutWidgetStatistics.UserWidgetNum += 1;
	}
	else if (bIsCanvasPanel)
	{
		OutWidgetStatistics.CanvasPanelNum += 1;
	}
}

#pragma endregion FUMGOutlinerWidgetsTreeItem

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#pragma region SUMGOutlinerWidgetsTreeRow

/** 控件图标颜色 */
constexpr FLinearColor WidgetIconColor = FLinearColor(1.0f, 1.0f, 1.0f, 0.5f);

/** 名称字体信息 */
const FSlateFontInfo TitleFontInfo = FCoreStyle::GetDefaultFontStyle("Bold", 10);
/** 名称文本颜色 */
const FSlateColor TitleTextColor = FSlateColor(FLinearColor(1.0f, 1.0f, 1.0f, 1.0f));
/** 名称文本颜色 */
const FSlateColor TitleTextColor_Invalid = FSlateColor(FLinearColor(1.0f, 1.0f, 1.0f, 0.5f));
/** 名称文本颜色 */
const FSlateColor TitleTextColor_Volatile = FSlateColor(FLinearColor(1.0f, 0.2f, 0.2f, 1.0f));

/** 名称字体信息 */
const FSlateFontInfo SubtitleFontInfo = FCoreStyle::GetDefaultFontStyle("Regular", 10);
/** 名称文本颜色 */
const FSlateColor SubtitleTextColor = FSlateColor(FLinearColor(1.0f, 1.0f, 1.0f, 1.0f));
/** 名称文本颜色 */
const FSlateColor SubtitleTextColor_Volatile = FSlateColor(FLinearColor(1.0f, 0.2f, 0.2f, 1.0f));

/** 标签字体信息 */
const FSlateFontInfo TagsFontInfo = FCoreStyle::GetDefaultFontStyle("Italic", 10);
/** 标签文本颜色 */
const FSlateColor TagsTextColor = FSlateColor(FLinearColor(0.6f, 0.6f, 0.6f, 1.0f));

/** 调试信息字体信息 */
const FSlateFontInfo DebugInfoFontInfo = FCoreStyle::GetDefaultFontStyle("Italic", 10);
/** 调试信息文本颜色 */
const FSlateColor DebugInfoTextColor = FSlateColor(FLinearColor(0.6f, 0.6f, 0.6f, 1.0f));

/** 可视性图标颜色 */
constexpr FLinearColor VisibilityIconColor_Default = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);
/** 可视性图标颜色 */
constexpr FLinearColor VisibilityIconColor_Visible = FLinearColor(1.0f, 0.2f, 0.2f, 1.0f);
/** 可视性图标颜色 */
constexpr FLinearColor VisibilityIconColor_SelfHitTestInvisible = FLinearColor(0.3f, 1.0f, 0.3f, 1.0f);
/** 可视性图标颜色 */
constexpr FLinearColor VisibilityIconColor_HitTestInvisible = FLinearColor(0.1f, 0.6f, 1.0f, 1.0f);
/** 可视性图标颜色 */
constexpr FLinearColor VisibilityIconColor_Hidden = FLinearColor(1.0f, 0.5f, 0.1f, 1.0f);
/** 可视性图标颜色 */
constexpr FLinearColor VisibilityIconColor_Collapsed = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);

void SUMGOutlinerWidgetsTreeRow::Construct(
	const FArguments& InArgs,
	const TSharedPtr<FUMGOutlinerWidgetsTreeItem>& InItemData,
	const TSharedRef<STableViewBase>& InTableView
)
{
	ItemData = InItemData;

	// 记录控件原始可视性
	OriginalWidgetVisibility = ESlateVisibility::HitTestInvisible;
	if (ItemData->Widget.IsValid())
	{
		OriginalWidgetVisibility = ItemData->Widget->GetVisibility();
	}
	else
	{
		OriginalWidgetVisibility = ESlateVisibility::SelfHitTestInvisible;
	}

	// 资产导航文本样式
	static FTextBlockStyle* AssetNavigationTextStyle;
	if (!AssetNavigationTextStyle)
	{
		const FHyperlinkStyle& HyperlinkStyle = FAppStyle::Get().GetWidgetStyle<FHyperlinkStyle>("Common.GotoBlueprintHyperlink");
		AssetNavigationTextStyle = new FTextBlockStyle(HyperlinkStyle.TextStyle);
		AssetNavigationTextStyle->SetOverflowPolicy(ETextOverflowPolicy::Ellipsis);
	}

	// 创建视图
	STableRow::Construct(
		STableRow::FArguments()
		.Padding(0.0f)
		.Content()
		[
			SNew(SHorizontalBox)

			// Icon
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				SNew(SImage)
				.Image(GetWidgetIcon())
				.ToolTipText(this, &SUMGOutlinerWidgetsTreeRow::GetWidgetIconTooltipText)
				.ColorAndOpacity(WidgetIconColor)
			]

			// Name
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.Padding(4, 0, 0, 0)
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Center)
			[
				SNew(SHorizontalBox)
				.Clipping(EWidgetClipping::ClipToBounds)
				// Title
				+ SHorizontalBox::Slot()
				.AutoWidth()
				[
					SNew(STextBlock)
					.Text(this, &SUMGOutlinerWidgetsTreeRow::GetTitleText)
					.Font(TitleFontInfo)
					.ColorAndOpacity(this, &SUMGOutlinerWidgetsTreeRow::GetTitleTextColor)
					.HighlightText(InArgs._HighlightText)
				]
				// Subtitle
				+ SHorizontalBox::Slot()
				.Padding(FMargin(4.0f, 0.0f))
				.AutoWidth()
				[
					SNew(STextBlock)
					.Visibility(this, &SUMGOutlinerWidgetsTreeRow::GetSubtitleVisibility)
					.Text(this, &SUMGOutlinerWidgetsTreeRow::GetSubtitleText)
					.Font(SubtitleFontInfo)
					.ColorAndOpacity(this, &SUMGOutlinerWidgetsTreeRow::GetSubtitleTextColor)
					.HighlightText(InArgs._HighlightText)
				]
				// Tags
				+ SHorizontalBox::Slot()
				.Padding(FMargin(4.0f, 0.0f))
				.AutoWidth()
				[
					SNew(STextBlock)
					.Text(this, &SUMGOutlinerWidgetsTreeRow::GetTagsText)
					.ToolTipText(this, &SUMGOutlinerWidgetsTreeRow::GetTagsTooltipText)
					.Font(TagsFontInfo)
					.ColorAndOpacity(TagsTextColor)
					.HighlightText(InArgs._HighlightText)
				]
			]

			// AssetNavigate
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.MaxWidth(200.0f)
			.Padding(FMargin(2.0f, 0.0f))
			[
				SNew(SHyperlink)
				.Padding(FMargin(1.0f, 0.0f))
				.Style(FAppStyle::Get(), "Common.GotoBlueprintHyperlink")
				.TextStyle(AssetNavigationTextStyle)
				.Visibility(this, &SUMGOutlinerWidgetsTreeRow::GetAssetNavigateVisibility)
				.Text(this, &SUMGOutlinerWidgetsTreeRow::GetAssetNavigateText)
				.ToolTipText(this, &SUMGOutlinerWidgetsTreeRow::GetAssetNavigateTooltipText)
				.OnNavigate(this, &SUMGOutlinerWidgetsTreeRow::OnAssetNavigate)
			]

			// DebugInfo
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(FMargin(2.0f, 0.0f))
			[
				SNew(STextBlock)
				.Visibility(this, &SUMGOutlinerWidgetsTreeRow::GetDebugInfoVisibility)
				.Text(this, &SUMGOutlinerWidgetsTreeRow::GetDebugInfoText)
				.ToolTipText(this, &SUMGOutlinerWidgetsTreeRow::GetDebugInfoTooltipText)
				.Font(DebugInfoFontInfo)
				.ColorAndOpacity(DebugInfoTextColor)
			]

			// WidgetVisibilityToggle
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(FMargin(2.0f, 0.0f))
			.VAlign(VAlign_Center)
			[
				SNew(SButton)
				.ContentPadding(FMargin(1.0f, 0.0f))
				.ButtonStyle(FAppStyle::Get(), "HoverHintOnly")
				.ForegroundColor(FCoreStyle::Get().GetSlateColor("Foreground"))
				.ToolTipText(this, &SUMGOutlinerWidgetsTreeRow::GetWidgetVisibilityTooltipText)
				.OnClicked(this, &SUMGOutlinerWidgetsTreeRow::OnWidgetVisibilityButtonClick)
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Font(FAppStyle::Get().GetFontStyle("FontAwesome.10"))
					.Text(this, &SUMGOutlinerWidgetsTreeRow::GetWidgetVisibilityBrush)
					.ColorAndOpacity(this, &SUMGOutlinerWidgetsTreeRow::GetWidgetVisibilityBrushColor)
				]
			]

		],
		InTableView
	);
}

#pragma region WidgetIcon

const FSlateBrush* SUMGOutlinerWidgetsTreeRow::GetWidgetIcon() const
{
	if (ItemData->Widget.IsValid())
	{
		const UClass* WidgetClass = ItemData->Widget->GetClass();
		const FSlateIcon WidgetIcon = FSlateIconFinder::FindIconForClass(WidgetClass);
		return WidgetIcon.GetIcon();
	}
	return nullptr;
}

FText SUMGOutlinerWidgetsTreeRow::GetWidgetIconTooltipText() const
{
	if (ItemData->Widget.IsValid())
	{
		return FText::FromString(ItemData->GetWidgetClassName());
	}
	return FText::GetEmpty();
}

#pragma endregion WidgetIcon

#pragma region Title

FText SUMGOutlinerWidgetsTreeRow::GetTitleText() const
{
	if (!ItemData->Widget.IsValid())
	{
		return FText::FromString(TEXT("<Invalid>"));
	}
	if (!ItemData->CustomDisplayName.IsEmpty())
	{
		return ItemData->CustomDisplayName;
	}
	return ItemData->WidgetName;
}

FSlateColor SUMGOutlinerWidgetsTreeRow::GetTitleTextColor() const
{
	if (!ItemData->Widget.IsValid())
	{
		return TitleTextColor_Invalid;
	}
	if (ItemData->IsWidgetVolatile())
	{
		return TitleTextColor_Volatile;
	}
	return TitleTextColor;
}

#pragma endregion Title

#pragma region Subtitle

EVisibility SUMGOutlinerWidgetsTreeRow::GetSubtitleVisibility() const
{
	if (ItemData->Widget.IsValid())
	{
		if (!ItemData->CustomDisplayName.IsEmpty())
		{
			return EVisibility::Visible;
		}
	}
	return EVisibility::Collapsed;
}

FText SUMGOutlinerWidgetsTreeRow::GetSubtitleText() const
{
	if (ItemData->Widget.IsValid())
	{
		return FText::Format(LOCTEXT("SubtitleFormat", "({0})"), ItemData->WidgetName);
	}
	return FText::GetEmpty();
}

FSlateColor SUMGOutlinerWidgetsTreeRow::GetSubtitleTextColor() const
{
	if (ItemData->Widget.IsValid())
	{
		if (ItemData->IsWidgetVolatile())
		{
			return SubtitleTextColor_Volatile;
		}
	}
	return SubtitleTextColor;
}

#pragma endregion Subtitle

#pragma region Tags

FText SUMGOutlinerWidgetsTreeRow::GetTagsText() const
{
	const UWidget* Widget = ItemData->Widget.Get();
	if (!Widget)
	{
		return FText::GetEmpty();
	}

	// 预分配空间
	TArray<FString> Tags;
	Tags.Reserve(8);

	// 自定义标签
	if (ItemData->CustomTags.Num() > 0)
	{
		Tags.Append(ItemData->CustomTags);
	}

	// 文本内容
	if (ItemData->IsTextWidget() && Settings.bEnablePreviewTextContent)
	{
		// 提取文本内容
		if (const TFunction<FText(const UWidget*)>* TextExtractor = GetTextExtractor(Widget->GetClass()))
		{
			const FString TextContent = (*TextExtractor)(Widget).ToString();
			Tags.Add(FString::Printf(TEXT("\"%s\""), *TextContent));
		}
	}

	// 可视但透明
	if (Widget->IsVisible() && FMath::IsNearlyZero(Widget->GetRenderOpacity()))
	{
		Tags.Add(TEXT("Transparent"));
	}

	// 剪切
	const EWidgetClipping WidgetClipping = Widget->GetClipping();
	if (WidgetClipping != EWidgetClipping::Inherit)
	{
		Tags.Add(FUMGOutlinerUtils::LexToString(WidgetClipping));
	}

	// 流方向偏好
	const EFlowDirectionPreference WidgetFlowDirectionPreference = Widget->GetFlowDirectionPreference();
	if (WidgetFlowDirectionPreference != EFlowDirectionPreference::Inherit)
	{
		Tags.Add(FUMGOutlinerUtils::LexToString(WidgetFlowDirectionPreference));
	}

	// 如果没有标签直接返回空文本
	if (Tags.IsEmpty())
	{
		return FText::GetEmpty();
	}

	return FText::FromString(FString::Join(Tags, TEXT(" | ")));
}

FText SUMGOutlinerWidgetsTreeRow::GetTagsTooltipText() const
{
	const UWidget* Widget = ItemData->Widget.Get();
	if (!Widget)
	{
		return FText::GetEmpty();
	}

	// 预分配空间
	TArray<FString> Tags;
	Tags.Reserve(8);

	// 自定义标签
	if (ItemData->CustomTags.Num() > 0)
	{
		const FString CustomTagsString = FString::Join(ItemData->CustomTags, TEXT(" | "));
		Tags.Add(FString::Printf(TEXT("CustomTags: %s"), *CustomTagsString));
	}

	// 文本内容
	if (ItemData->IsTextWidget() && Settings.bEnablePreviewTextContent)
	{
		// 提取文本内容
		if (const TFunction<FText(const UWidget*)>* TextExtractor = GetTextExtractor(Widget->GetClass()))
		{
			const FString TextContent = (*TextExtractor)(Widget).ToString();
			Tags.Add(FString::Printf(TEXT("Text: \"%s\""), *TextContent));
		}
	}

	// 可视但透明
	if (Widget->IsVisible() && FMath::IsNearlyZero(Widget->GetRenderOpacity()))
	{
		Tags.Add(FString::Printf(TEXT("Visibility: %s"), FUMGOutlinerUtils::LexToString(Widget->GetVisibility())));
		Tags.Add(FString::Printf(TEXT("RenderOpacity: %f"), Widget->GetRenderOpacity()));
	}

	// 剪切
	const EWidgetClipping WidgetClipping = Widget->GetClipping();
	if (WidgetClipping != EWidgetClipping::Inherit)
	{
		Tags.Add(FString::Printf(TEXT("Clipping: %s"), FUMGOutlinerUtils::LexToString(WidgetClipping)));
	}

	// 流方向偏好
	const EFlowDirectionPreference WidgetFlowDirectionPreference = Widget->GetFlowDirectionPreference();
	if (WidgetFlowDirectionPreference != EFlowDirectionPreference::Inherit)
	{
		Tags.Add(FString::Printf(TEXT("FlowDirectionPreference: %s"), FUMGOutlinerUtils::LexToString(WidgetFlowDirectionPreference)));
	}

	// 如果没有标签直接返回空文本
	if (Tags.IsEmpty())
	{
		return FText::GetEmpty();
	}

	return FText::FromString(FString::Join(Tags, TEXT("\n")));
}

#pragma endregion Tags

#pragma region DebugInfo

EVisibility SUMGOutlinerWidgetsTreeRow::GetDebugInfoVisibility() const
{
	if (Settings.bEnableWidgetDebugInfo)
	{
		return EVisibility::Visible;
	}
	return EVisibility::Collapsed;
}

FText SUMGOutlinerWidgetsTreeRow::GetDebugInfoText() const
{
	if (ItemData->Widget.IsValid())
	{
		const TSharedPtr<SWidget> CachedWidget = ItemData->Widget->GetCachedWidget();
		return FText::Format(
			LOCTEXT("DebugInfo", "{0}|{1}"),
			FText::AsNumber(CachedWidget->GetPersistentState().LayerId, &FNumberFormattingOptions::DefaultNoGrouping()),
			FText::AsNumber(CachedWidget->GetPersistentState().OutgoingLayerId, &FNumberFormattingOptions::DefaultNoGrouping())
		);
	}
	return FText::GetEmpty();
}

FText SUMGOutlinerWidgetsTreeRow::GetDebugInfoTooltipText() const
{
	if (ItemData->Widget.IsValid())
	{
		const TSharedPtr<SWidget> CachedWidget = ItemData->Widget->GetCachedWidget();
		return FText::Format(
			LOCTEXT("DebugInfoToolTip", "LayerId: {0}\nOutgoingLayerId: {1}\nbParentEnabled: {2}"),
			FText::AsNumber(CachedWidget->GetPersistentState().LayerId, &FNumberFormattingOptions::DefaultNoGrouping()),
			FText::AsNumber(CachedWidget->GetPersistentState().OutgoingLayerId, &FNumberFormattingOptions::DefaultNoGrouping()),
			FText::AsNumber(CachedWidget->GetPersistentState().bParentEnabled, &FNumberFormattingOptions::DefaultNoGrouping())
		);
	}
	return FText::GetEmpty();
}

#pragma endregion DebugInfo

#pragma region AssetNavigate

EVisibility SUMGOutlinerWidgetsTreeRow::GetAssetNavigateVisibility() const
{
	if (IsHovered() && ItemData->HasAssetData())
	{
		return EVisibility::Visible;
	}
	return EVisibility::Collapsed;
}

FText SUMGOutlinerWidgetsTreeRow::GetAssetNavigateText() const
{
	if (ItemData->HasAssetData())
	{
		return FText::FromString(ItemData->GetAssetName());
	}
	return FText::GetEmpty();
}

FText SUMGOutlinerWidgetsTreeRow::GetAssetNavigateTooltipText() const
{
	if (ItemData->HasAssetData())
	{
		return FText::Format(LOCTEXT("AssetNavigateTooltip", "Show asset \"{0}\" in ContentBrowser"), FText::FromString(ItemData->GetAssetName()));
	}
	return FText::GetEmpty();
}

void SUMGOutlinerWidgetsTreeRow::OnAssetNavigate() const
{
	// 在内容浏览器中展示资产
	const FAssetData AssetData = ItemData->GetAssetData();
	if (AssetData.IsValid())
	{
		FUMGOutlinerUtils::ShowAssetInContentBrowser(AssetData);
	}
}

#pragma endregion AssetNavigate

#pragma region WidgetVisibility

FText SUMGOutlinerWidgetsTreeRow::GetWidgetVisibilityBrush() const
{
	if (ItemData->Widget.IsValid())
	{
		if (ItemData->Widget->IsVisible())
		{
			return FEditorFontGlyphs::Eye;
		}
		else
		{
			return FEditorFontGlyphs::Eye_Slash;
		}
	}
	return FText::GetEmpty();
}

FSlateColor SUMGOutlinerWidgetsTreeRow::GetWidgetVisibilityBrushColor() const
{
	if (Settings.bEnableWidgetVisibilityIconColorization)
	{
		if (ItemData->Widget.IsValid())
		{
			switch (ItemData->Widget->GetVisibility())
			{
			case ESlateVisibility::Visible:
				return VisibilityIconColor_Visible;
			case ESlateVisibility::SelfHitTestInvisible:
				return VisibilityIconColor_SelfHitTestInvisible;
			case ESlateVisibility::HitTestInvisible:
				return VisibilityIconColor_HitTestInvisible;
			case ESlateVisibility::Hidden:
				return VisibilityIconColor_Hidden;
			case ESlateVisibility::Collapsed:
				return VisibilityIconColor_Collapsed;
			}
		}
	}
	return VisibilityIconColor_Default;
}

FText SUMGOutlinerWidgetsTreeRow::GetWidgetVisibilityTooltipText() const
{
	if (ItemData->Widget.IsValid())
	{
		return FText::FromString(FUMGOutlinerUtils::LexToString(ItemData->Widget->GetVisibility()));
	}
	return FText::GetEmpty();
}

FReply SUMGOutlinerWidgetsTreeRow::OnWidgetVisibilityButtonClick()
{
	if (ItemData->Widget.IsValid())
	{
		const ESlateVisibility Visibility = ItemData->Widget->GetVisibility();
		if (Visibility == ESlateVisibility::Hidden || Visibility == ESlateVisibility::Collapsed)
		{
			// 显
			if (OriginalWidgetVisibility != ESlateVisibility::Hidden && OriginalWidgetVisibility != ESlateVisibility::Collapsed)
			{
				// 优先恢复为原始的显态
				ItemData->Widget->SetVisibility(OriginalWidgetVisibility);
			}
			else
			{
				ItemData->Widget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			}
		}
		else
		{
			// 隐
			if (OriginalWidgetVisibility == ESlateVisibility::Hidden || OriginalWidgetVisibility == ESlateVisibility::Collapsed)
			{
				// 优先恢复为原始的隐态
				ItemData->Widget->SetVisibility(OriginalWidgetVisibility);
			}
			else
			{
				ItemData->Widget->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
	}

	// 对于WidgetComponent控件需要主动请求渲染更新，否则属性修改可能不会生效（表现上）
	if (ItemData->WidgetComponent.IsValid())
	{
		ItemData->WidgetComponent->RequestRenderUpdate();
	}

	return FReply::Handled();
}

#pragma endregion WidgetVisibility

#pragma endregion SUMGOutlinerWidgetsTreeRow

#undef LOCTEXT_NAMESPACE
