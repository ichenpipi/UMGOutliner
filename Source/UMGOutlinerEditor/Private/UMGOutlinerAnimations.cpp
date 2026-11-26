// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#include "UMGOutlinerAnimations.h"

#include "ISequencer.h"
#include "ISequencerModule.h"
#include "Animation/WidgetAnimation.h"
#include "Blueprint/UserWidget.h"
#include "Misc/TextFilter.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SScrollBorder.h"
#include "Widgets/Views/STableRow.h"
#include "Modules/ModuleManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Misc/UMGOutlinerUtils.h"

#define LOCTEXT_NAMESPACE "UMGOutlinerEditorModule"

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#pragma region SUMGOutlinerAnimationListItem

void SUMGOutlinerAnimationListItem::Construct(
	const FArguments& InArgs,
	TSharedPtr<FUMGOutlinerAnimationListItem> InItemData,
	const TSharedRef<STableViewBase>& InOwnerTableView
)
{
	ItemData = InItemData;

	STableRow::Construct(
		STableRow::FArguments()
		.Padding(FMargin(3.0f, 2.0f))
		.Content()
		[
			SNew(STextBlock)
			.Font(FCoreStyle::Get().GetFontStyle("NormalFont"))
			.Text(this, &SUMGOutlinerAnimationListItem::GetDisplayText)
		],
		InOwnerTableView
	);
}

FText SUMGOutlinerAnimationListItem::GetDisplayText() const
{
	if (ItemData.IsValid() && ItemData->Animation.IsValid())
	{
		return ItemData->Animation->GetDisplayName();
	}
	return FText::FromString("<None>");
}

#pragma endregion SUMGOutlinerAnimationListItem

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#pragma region SUMGOutlinerAnimations

SUMGOutlinerAnimations::SUMGOutlinerAnimations()
{
}

SUMGOutlinerAnimations::~SUMGOutlinerAnimations()
{
}

void SUMGOutlinerAnimations::Construct(const FArguments& InArgs)
{
	SAssignNew(AnimationListView, SUMGOutlinerAnimationListView)
	.SelectionMode(ESelectionMode::Single)
	.OnGenerateRow(this, &SUMGOutlinerAnimations::OnAnimationListViewGenerateRow)
	.OnSelectionChanged(this, &SUMGOutlinerAnimations::OnAnimationListViewSelectionChanged)
	.OnMouseButtonDoubleClick(this, &SUMGOutlinerAnimations::OnAnimationListViewMouseButtonDoubleClick)
	.OnContextMenuOpening(this, &SUMGOutlinerAnimations::OnAnimationListViewContextMenuOpening)
	.ListItemsSource(&AnimationListItemsSource);

	this->ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(FMargin(2.0f, 2.0f))
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			[
				SNew(SSplitter)

				// AnimationList
				+ SSplitter::Slot()
				.Value(0.15f)
				[
					SNew(SVerticalBox)

					// 搜索栏
					+ SVerticalBox::Slot()
					.Padding(2)
					.AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot()
						.Padding(2.0f, 0.0f)
						.VAlign(VAlign_Center)
						[
							SAssignNew(SearchBoxPtr, SSearchBox)
							.HintText(LOCTEXT("SearchAnimations", "Search Animations"))
							.OnTextChanged(this, &SUMGOutlinerAnimations::OnSearchBoxTextChanged)
						]
					]

					// 列表
					+ SVerticalBox::Slot()
					.FillHeight(1.0f)
					[
						SNew(SScrollBorder, AnimationListView.ToSharedRef())
						[
							AnimationListView.ToSharedRef()
						]
					]
				]

				// Sequencer
				+ SSplitter::Slot()
				.Value(0.85f)
				[
					SNew(SOverlay)

					// Sequencer
					+ SOverlay::Slot()
					[
						SAssignNew(SequencerContainer, SOverlay)
						+ SOverlay::Slot()
						[
							GetOrCreateSequencer()->GetSequencerWidget()
						]
					]

					// NoAnimationTextBlock
					+ SOverlay::Slot()
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					[
						SAssignNew(NoAnimationTextBlockPtr, STextBlock)
						.TextStyle(FAppStyle::Get(), "UMGEditor.NoAnimationFont")
						.Text(LOCTEXT("NoAnimationSelected", "No Animation Selected"))
					]
				]
			]
		]
	];

	// 初始化
	ChangeViewedAnimation(nullptr);
	UpdateAnimationList();
}

#pragma region AnimationListView

TSharedRef<ITableRow> SUMGOutlinerAnimations::OnAnimationListViewGenerateRow(TSharedPtr<FUMGOutlinerAnimationListItem> InItemData, const TSharedRef<STableViewBase>& InOwnerTableView)
{
	return SNew(SUMGOutlinerAnimationListItem, InItemData, InOwnerTableView);
}

void SUMGOutlinerAnimations::OnAnimationListViewSelectionChanged(TSharedPtr<FUMGOutlinerAnimationListItem> InItemData, ESelectInfo::Type SelectionInfo)
{
	if (InItemData.IsValid() && InItemData->Animation.IsValid())
	{
		ChangeViewedAnimation(InItemData->Animation.Get());
	}
	else
	{
		ChangeViewedAnimation(nullptr);
	}
}

void SUMGOutlinerAnimations::OnAnimationListViewMouseButtonDoubleClick(TSharedPtr<FUMGOutlinerAnimationListItem> InItemData)
{
	if (SequencerPtr.IsValid())
	{
		SequencerPtr->SetPlaybackSpeed(1.0f);
		SequencerPtr->OnPlay(true);
	}
}

TSharedPtr<SWidget> SUMGOutlinerAnimations::OnAnimationListViewContextMenuOpening() const
{
	FMenuBuilder MenuBuilder(true, nullptr);

	const TArray<TSharedPtr<FUMGOutlinerAnimationListItem>> ItemDataArray = AnimationListView->GetSelectedItems();
	if (ItemDataArray.IsEmpty())
	{
		return MenuBuilder.MakeWidget();
	}

	const TSharedPtr<FUMGOutlinerAnimationListItem> ItemData = ItemDataArray[0];

	// 复制动画名称
	const FString AnimationName = ItemData->Animation->GetName();
	if (!AnimationName.IsEmpty())
	{
		MenuBuilder.AddMenuEntry(
			LOCTEXT("CopyAnimationName", "Copy Animation Name"),
			FText::Format(
				LOCTEXT("CopyAnimationNameToolTip", "Copy the animation name to the clipboard:\n{0}"),
				FText::FromString(AnimationName)
			),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "GenericCommands.Copy"),
			FUIAction(FExecuteAction::CreateLambda([=]()
			{
				FPlatformApplicationMisc::ClipboardCopy(*AnimationName);
			}))
		);
	}

	return MenuBuilder.MakeWidget();
}

#pragma endregion AnimationListView

#pragma region SearchBox

void SUMGOutlinerAnimations::OnSearchBoxTextChanged(const FText& InSearchText)
{
	UpdateAnimationList();
}

#pragma endregion SearchBox

#pragma region Sequencer

TSharedPtr<ISequencer> SUMGOutlinerAnimations::GetOrCreateSequencer()
{
	if (!SequencerPtr.IsValid())
	{
		FSequencerInitParams SequencerInitParams;
		{
			FSequencerViewParams ViewParams(TEXT("UMGOutlinerSequencerViewParams"));
			{
				ViewParams.bReadOnly = true;
			}
			SequencerInitParams.ViewParams = ViewParams;

			SequencerInitParams.RootSequence = UWidgetAnimation::GetNullAnimation();

			SequencerInitParams.bEditWithinLevelEditor = false;

			SequencerInitParams.PlaybackContext = TAttribute<UObject*>(
				this, &SUMGOutlinerAnimations::GetAnimationPlaybackContext
			);
			SequencerInitParams.EventContexts = TAttribute<TArray<UObject*>>(
				this, &SUMGOutlinerAnimations::GetAnimationEventContexts
			);

			SequencerInitParams.HostCapabilities.bSupportsSaveMovieSceneAsset = false;
			SequencerInitParams.HostCapabilities.bSupportsCurveEditor = false;
			SequencerInitParams.HostCapabilities.bSupportsRecording = false;
			SequencerInitParams.HostCapabilities.bSupportsAddFromContentBrowser = false;
			SequencerInitParams.HostCapabilities.bSupportsSidebar = false;
			SequencerInitParams.HostCapabilities.bSupportsViewportSelectability = false;
		};

		ISequencerModule& SequencerModule = FModuleManager::LoadModuleChecked<ISequencerModule>("Sequencer");
		SequencerPtr = SequencerModule.CreateSequencer(SequencerInitParams);

		SequencerPtr->OnMovieSceneDataChanged().AddSP(this, &SUMGOutlinerAnimations::OnMovieSceneDataChanged);
		SequencerPtr->OnMovieSceneBindingsPasted().AddSP(this, &SUMGOutlinerAnimations::OnMovieSceneBindingsPasted);
	}

	return SequencerPtr;
}

UObject* SUMGOutlinerAnimations::GetAnimationPlaybackContext() const
{
	return UserWidgetPtr.Get();
}

TArray<UObject*> SUMGOutlinerAnimations::GetAnimationEventContexts() const
{
	TArray<UObject*> EventContexts;
	EventContexts.Add(UserWidgetPtr.Get());
	return EventContexts;
}

void SUMGOutlinerAnimations::OnMovieSceneDataChanged(EMovieSceneDataChangeType DataChangeType)
{
}

void SUMGOutlinerAnimations::OnMovieSceneBindingsPasted(const TArray<FMovieSceneBinding>& BindingsPasted)
{
}

#pragma endregion Sequencer

void SUMGOutlinerAnimations::UpdateAnimationList()
{
	// 过滤器
	struct Local
	{
		static void ItemToString(TObjectPtr<UWidgetAnimation> InAnimation, OUT TArray<FString>& OutFilterStrings)
		{
			OutFilterStrings.Add(InAnimation->GetName());
		}
	};
	TTextFilter<TObjectPtr<UWidgetAnimation>> TextFilter(
		TTextFilter<TObjectPtr<UWidgetAnimation>>::FItemToStringArray::CreateStatic(&Local::ItemToString)
	);
	TextFilter.SetRawFilterText(SearchBoxPtr->GetSearchText());
	SearchBoxPtr->SetError(TextFilter.GetFilterErrorText());

	// 过滤动画列表
	AnimationListItemsSource.Reset();
	for (const TObjectPtr<UWidgetAnimation> WidgetAnimation : WidgetAnimations)
	{
		if (TextFilter.PassesFilter(WidgetAnimation))
		{
			AnimationListItemsSource.Add(MakeShareable(new FUMGOutlinerAnimationListItem(WidgetAnimation)));
		}
	}

	// 刷新动画列表视图
	AnimationListView->RequestListRefresh();
}

void SUMGOutlinerAnimations::ChangeViewedAnimation(UWidgetAnimation* InAnimation)
{
	if (SequencerPtr.IsValid())
	{
		if (InAnimation)
		{
			SequencerPtr->ResetToNewRootSequence(*InAnimation);
			SequencerPtr->GetSequencerWidget()->SetEnabled(true);
		}
		else
		{
			SequencerPtr->ResetToNewRootSequence(*UWidgetAnimation::GetNullAnimation());
			SequencerPtr->GetSequencerWidget()->SetEnabled(false);
			SequencerPtr->SetAutoChangeMode(EAutoChangeMode::None);
		}
	}

	// 显隐无动画遮罩
	NoAnimationTextBlockPtr->SetVisibility(InAnimation ? EVisibility::Collapsed : EVisibility::Visible);
}

void SUMGOutlinerAnimations::SetUserWidget(const TWeakObjectPtr<UUserWidget> InUserWidget)
{
	if (InUserWidget != nullptr && InUserWidget == UserWidgetPtr)
	{
		return;
	}
	UserWidgetPtr = InUserWidget;

	// 获取控件上的动画
	WidgetAnimations.Reset();
	if (UserWidgetPtr.IsValid())
	{
		FUMGOutlinerUtils::GetUserWidgetAnimations(UserWidgetPtr.Get(), WidgetAnimations);
	}

	// 暂停播放
	if (SequencerPtr.IsValid())
	{
		SequencerPtr->Pause();
	}

	// 取消预览的动画
	ChangeViewedAnimation(nullptr);
	// 刷新动画列表
	UpdateAnimationList();
}

void SUMGOutlinerAnimations::Dispose()
{
	// 释放Sequencer引用
	if (SequencerPtr.IsValid())
	{
		SequencerPtr->OnMovieSceneDataChanged().RemoveAll(this);
		SequencerPtr->OnMovieSceneBindingsPasted().RemoveAll(this);
		// SequencerPtr->Close();
		SequencerPtr.Reset();
	}
}

#pragma endregion SUMGOutlinerAnimations

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#undef LOCTEXT_NAMESPACE
