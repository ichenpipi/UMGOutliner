// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#pragma once

#include "ISequencer.h"
#include "Animation/WidgetAnimation.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Views/STableRow.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SListView.h"

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#pragma region FUMGOutlinerAnimationListItem

struct FUMGOutlinerAnimationListItem : public TSharedFromThis<FUMGOutlinerAnimationListItem>
{
	FUMGOutlinerAnimationListItem(TWeakObjectPtr<UWidgetAnimation> InAnimation)
		: Animation(InAnimation)
	{
	}

	TWeakObjectPtr<UWidgetAnimation> Animation;
};

#pragma endregion FUMGOutlinerAnimationListItem

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#pragma region SUMGOutlinerAnimationListItem

class SUMGOutlinerAnimationListItem : public STableRow<TSharedPtr<FUMGOutlinerAnimationListItem>>
{
public:
	SLATE_BEGIN_ARGS(SUMGOutlinerAnimationListItem)
		{
		}

	SLATE_END_ARGS()

private:
	TSharedPtr<FUMGOutlinerAnimationListItem> ItemData;

public:
	void Construct(
		const FArguments& InArgs,
		TSharedPtr<FUMGOutlinerAnimationListItem> InItemData,
		const TSharedRef<STableViewBase>& InOwnerTableView
	);

private:
	FText GetDisplayText() const;
};

#pragma endregion SUMGOutlinerAnimationListItem

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#pragma region SUMGOutlinerAnimations

typedef SListView<TSharedPtr<FUMGOutlinerAnimationListItem>> SUMGOutlinerAnimationListView;

class SUMGOutlinerAnimations : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SUMGOutlinerAnimations)
		{
		}

	SLATE_END_ARGS()

private:
	TSharedPtr<FUICommandList> CommandList;

	TSharedPtr<SUMGOutlinerAnimationListView> AnimationListView;

	TSharedPtr<SSearchBox> SearchBoxPtr;

	TSharedPtr<SOverlay> SequencerContainer;

	TSharedPtr<STextBlock> NoAnimationTextBlockPtr;

	TArray<TSharedPtr<FUMGOutlinerAnimationListItem>> AnimationListItemsSource;

	TSharedPtr<ISequencer> SequencerPtr;

	TWeakObjectPtr<UUserWidget> UserWidgetPtr;

	TArray<TObjectPtr<UWidgetAnimation>> WidgetAnimations;

public:
	SUMGOutlinerAnimations();
	virtual ~SUMGOutlinerAnimations() override;

	void Construct(const FArguments& InArgs);

private:
	TSharedPtr<ISequencer> GetOrCreateSequencer();
	UObject* GetAnimationPlaybackContext() const;
	TArray<UObject*> GetAnimationEventContexts() const;
	void OnMovieSceneDataChanged(EMovieSceneDataChangeType DataChangeType);
	void OnMovieSceneBindingsPasted(const TArray<FMovieSceneBinding>& BindingsPasted);

	TSharedRef<ITableRow> OnAnimationListViewGenerateRow(TSharedPtr<FUMGOutlinerAnimationListItem> InItemData, const TSharedRef<STableViewBase>& InOwnerTableView);
	void OnAnimationListViewSelectionChanged(TSharedPtr<FUMGOutlinerAnimationListItem> InItemData, ESelectInfo::Type SelectionInfo);
	void OnAnimationListViewMouseButtonDoubleClick(TSharedPtr<FUMGOutlinerAnimationListItem> InItemData);
	TSharedPtr<SWidget> OnAnimationListViewContextMenuOpening() const;

	void OnSearchBoxTextChanged(const FText& InSearchText);

	void ChangeViewedAnimation(UWidgetAnimation* InAnimation);

	void UpdateAnimationList();

public:
	void SetUserWidget(TWeakObjectPtr<UUserWidget> InUserWidget);

	void Dispose();
};

#pragma endregion SUMGOutlinerAnimations
