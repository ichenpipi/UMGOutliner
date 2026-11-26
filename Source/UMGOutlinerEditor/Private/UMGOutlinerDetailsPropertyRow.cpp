// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#include "UMGOutlinerDetailsPropertyRow.h"

#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SCheckBox.h"
#include "Editor/EditorEngine.h"
#include "Widgets/WidgetConstants.h"
#include "Widgets/Input/SVectorInputBox.h"

#define LOCTEXT_NAMESPACE "UMGOutlinerEditorModule"

namespace MyConstants
{
	constexpr float RowHeight = 24.0f;

	constexpr float MinNameColumnWidth = 150.0f;
	constexpr float MinValueColumnSize = 0.5f;
	constexpr float MinRightColumnWidth = 22.0f;

	const FMargin NamePadding(20.0f, 0.0f, 10.0f, 0.0f);
	const FMargin ValuePadding(12.0f, 0.0f, 2.0f, 0.0f);

	constexpr float ValueUnitWidth = 125.0f;
	constexpr float ValueUnitWidth2X = ValueUnitWidth * 2;
	constexpr float ValueUnitWidth3X = ValueUnitWidth * 3;
}

float SUMGOutlinerDetailsPropertyRow::CachedNameColumnSize = 0.401f;

void SUMGOutlinerDetailsPropertyRow::Construct(
	const FArguments& InArgs,
	const TSharedPtr<FUMGOutlinerDetailsPropertyItem>& InItemData,
	const TSharedRef<STableViewBase>& InTableView
)
{
	ItemData = InItemData;

	STableRow::Construct(
		STableRow::FArguments()
		.Padding(FMargin(0.0f, 0.0f, 0.0f, 0.0f))
		.Content()
		[
			SNew(SBox)
			.Clipping(EWidgetClipping::OnDemand)
			.MinDesiredHeight(MyConstants::RowHeight)
			.MaxDesiredHeight(MyConstants::RowHeight)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::Get().GetBrush("DetailsView.GridLine"))
				.Padding(FMargin(1.0f, 0.0f, 1.0f, 1.0f))
				[
					SNew(SBorder)
					.BorderImage(FAppStyle::Get().GetBrush("DetailsView.CategoryMiddle"))
					.BorderBackgroundColor(this, &SUMGOutlinerDetailsPropertyRow::GetBackgroundColor)
					.Padding(0.0f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot()
						.HAlign(HAlign_Fill)
						.VAlign(VAlign_Fill)
						[
							// Name | Value | Right
							SNew(SSplitter)
							.Style(FAppStyle::Get(), "DetailsView.Splitter")
							.Orientation(Orient_Horizontal)
							.PhysicalSplitterHandleSize(1.0f)
							.HitDetectionSplitterHandleSize(5.0f)

							// Name
							+ SSplitter::Slot()
							.Value(this, &SUMGOutlinerDetailsPropertyRow::GetNameColumnSize)
							.OnSlotResized(this, &SUMGOutlinerDetailsPropertyRow::OnNameColumnResized)
							[
								SNew(SHorizontalBox)
								.Clipping(EWidgetClipping::OnDemand)

								// 文本
								+ SHorizontalBox::Slot()
								.Padding(MyConstants::NamePadding)
								.HAlign(HAlign_Left)
								.VAlign(VAlign_Center)
								.AutoWidth()
								[
									GetNameView().ToSharedRef()
								]
							]

							// Value
							+ SSplitter::Slot()
							.Value(this, &SUMGOutlinerDetailsPropertyRow::GetValueColumnWidth)
							.OnSlotResized(this, &SUMGOutlinerDetailsPropertyRow::OnValueColumnResized)
							.Resizable(false)
							[
								SNew(SHorizontalBox)
								.Clipping(EWidgetClipping::OnDemand)

								// 值
								+ SHorizontalBox::Slot()
								.Padding(MyConstants::ValuePadding)
								.HAlign(HAlign_Left)
								.VAlign(VAlign_Center)
								.AutoWidth()
								[
									GetValueView().ToSharedRef()
								]
							]

							// Right
							+ SSplitter::Slot()
							.Value(this, &SUMGOutlinerDetailsPropertyRow::GetRightColumnWidth)
							.OnSlotResized(this, &SUMGOutlinerDetailsPropertyRow::OnRightColumnResized)
							[
								SNew(SBox)
								.Clipping(EWidgetClipping::OnDemand)
							]
						]
					]
				]
			]
		],
		InTableView
	);
}

FSlateColor SUMGOutlinerDetailsPropertyRow::GetBackgroundColor() const
{
	return WidgetConstants::GetRowBackgroundColor(0, false);
}

float SUMGOutlinerDetailsPropertyRow::GetNameColumnSize() const
{
	return CachedNameColumnSize;
}

void SUMGOutlinerDetailsPropertyRow::OnNameColumnResized(const float InFillPercent)
{
	const float MinNameColumnSize = MyConstants::MinNameColumnWidth / GetCachedGeometry().Size.X;
	const float MaxNameColumnSize = 1.0f - MyConstants::MinValueColumnSize;
	CachedNameColumnSize = FMath::Clamp(InFillPercent, MinNameColumnSize, MaxNameColumnSize);
}

float SUMGOutlinerDetailsPropertyRow::GetValueColumnWidth() const
{
	return 1.0f - CachedNameColumnSize;
}

void SUMGOutlinerDetailsPropertyRow::OnValueColumnResized(const float InFillPercent)
{
}

float SUMGOutlinerDetailsPropertyRow::GetRightColumnWidth() const
{
	return MyConstants::MinRightColumnWidth / GetCachedGeometry().Size.X;
}

void SUMGOutlinerDetailsPropertyRow::OnRightColumnResized(const float InFillPercent)
{
}

FText SUMGOutlinerDetailsPropertyRow::GetNameText() const
{
	if (ItemData.IsValid())
	{
		return FText::FromString(ItemData->PropertyName);
	}
	return FText::GetEmpty();
}

FText SUMGOutlinerDetailsPropertyRow::GetToolTipText() const
{
	if (ItemData.IsValid())
	{
		return FText::FromString(ItemData->PropertyToolTip);
	}
	return FText::GetEmpty();
}

TSharedPtr<SWidget> SUMGOutlinerDetailsPropertyRow::GetNameView() const
{
	return SNew(SBox)
		[
			SNew(STextBlock)
			.Text(this, &SUMGOutlinerDetailsPropertyRow::GetNameText)
			.ToolTipText(this, &SUMGOutlinerDetailsPropertyRow::GetToolTipText)
			.Font(FAppStyle::GetFontStyle(WidgetConstants::PropertyFontStyle))
			.TextStyle(FAppStyle::Get(), "DetailsView.CategoryTextStyle")
		];
}

TSharedPtr<SWidget> SUMGOutlinerDetailsPropertyRow::GetValueView() const
{
	if (!ItemData.IsValid())
	{
		return nullptr;
	}

	switch (ItemData->PropertyType)
	{
	case FUMGOutlinerDetailsPropertyItem::EPropertyType::Int:
		{
			typedef SNumericEntryBox<int> SNumericBoxInt;
			return SNew(SBox)
				.MinDesiredWidth(MyConstants::ValueUnitWidth)
				.MaxDesiredWidth(MyConstants::ValueUnitWidth)
				[
					SNew(SNumericBoxInt)
					.IsEnabled(true)
					.Value(this, &SUMGOutlinerDetailsPropertyRow::GetIntValue)
					.Font(FAppStyle::GetFontStyle(WidgetConstants::PropertyFontStyle))
					.EditableTextBoxStyle(&FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox"))
				];
		}
	case FUMGOutlinerDetailsPropertyItem::EPropertyType::Float:
		{
			typedef SNumericEntryBox<float> SNumericBoxFloat;
			return SNew(SBox)
				.MinDesiredWidth(MyConstants::ValueUnitWidth)
				.MaxDesiredWidth(MyConstants::ValueUnitWidth)
				[
					SNew(SNumericBoxFloat)
					.IsEnabled(true)
					.Value(this, &SUMGOutlinerDetailsPropertyRow::GetFloatValue)
					.Font(FAppStyle::GetFontStyle(WidgetConstants::PropertyFontStyle))
					.EditableTextBoxStyle(&FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox"))
				];
		}
	case FUMGOutlinerDetailsPropertyItem::EPropertyType::Bool:
		{
			return SNew(SBox)
				.MinDesiredWidth(MyConstants::ValueUnitWidth)
				.MaxDesiredWidth(MyConstants::ValueUnitWidth)
				[
					SNew(SCheckBox)
					.IsEnabled(true)
					.IsChecked(this, &SUMGOutlinerDetailsPropertyRow::GetCheckBoxStateForBoolValue)
				];
		}
	case FUMGOutlinerDetailsPropertyItem::EPropertyType::String:
		{
			return SNew(SBox)
				[
					SNew(SEditableText)
					.IsEnabled(true)
					.Text(this, &SUMGOutlinerDetailsPropertyRow::GetTextForStringValue)
					.Font(FAppStyle::GetFontStyle(WidgetConstants::PropertyFontStyle))
				];
		}
	case FUMGOutlinerDetailsPropertyItem::EPropertyType::Vector2f:
		{
			typedef SNumericVectorInputBox<double, FVector2f, 2> SNumericVectorInputBoxVector2f;
			return SNew(SBox)
				.MinDesiredWidth(MyConstants::ValueUnitWidth2X)
				.MaxDesiredWidth(MyConstants::ValueUnitWidth2X)
				[
					SNew(SNumericVectorInputBoxVector2f)
					.IsEnabled(true)
					.Vector(this, &SUMGOutlinerDetailsPropertyRow::GetVector2fValue)
					.bColorAxisLabels(true)
					.Font(FAppStyle::GetFontStyle(WidgetConstants::PropertyFontStyle))
					.EditableTextBoxStyle(&FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox"))
				];
		}
	case FUMGOutlinerDetailsPropertyItem::EPropertyType::Vector2d:
		{
			typedef SNumericVectorInputBox<double, FVector2d, 2> SNumericVectorInputBoxVector2d;
			return SNew(SBox)
				.MinDesiredWidth(MyConstants::ValueUnitWidth2X)
				.MaxDesiredWidth(MyConstants::ValueUnitWidth2X)
				[
					SNew(SNumericVectorInputBoxVector2d)
					.IsEnabled(true)
					.Vector(this, &SUMGOutlinerDetailsPropertyRow::GetVector2dValue)
					.bColorAxisLabels(true)
					.Font(FAppStyle::GetFontStyle(WidgetConstants::PropertyFontStyle))
					.EditableTextBoxStyle(&FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox"))
				];
		}
	case FUMGOutlinerDetailsPropertyItem::EPropertyType::Vector3f:
		{
			typedef SNumericVectorInputBox<double, FVector3f, 3> SNumericVectorInputBoxVector3f;
			return SNew(SBox)
				.MinDesiredWidth(MyConstants::ValueUnitWidth3X)
				.MaxDesiredWidth(MyConstants::ValueUnitWidth3X)
				[
					SNew(SNumericVectorInputBoxVector3f)
					.IsEnabled(true)
					.Vector(this, &SUMGOutlinerDetailsPropertyRow::GetVector3fValue)
					.bColorAxisLabels(true)
					.Font(FAppStyle::GetFontStyle(WidgetConstants::PropertyFontStyle))
					.EditableTextBoxStyle(&FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox"))
				];
		}
	case FUMGOutlinerDetailsPropertyItem::EPropertyType::Vector3d:
		{
			typedef SNumericVectorInputBox<double, FVector3d, 3> SNumericVectorInputBoxVector3d;
			return SNew(SBox)
				.MinDesiredWidth(MyConstants::ValueUnitWidth3X)
				.MaxDesiredWidth(MyConstants::ValueUnitWidth3X)
				[
					SNew(SNumericVectorInputBoxVector3d)
					.IsEnabled(true)
					.Vector(this, &SUMGOutlinerDetailsPropertyRow::GetVector3dValue)
					.bColorAxisLabels(true)
					.Font(FAppStyle::GetFontStyle(WidgetConstants::PropertyFontStyle))
					.EditableTextBoxStyle(&FCoreStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox"))
				];
		}
	default:
		{
			return nullptr;
		};
	}
}

TOptional<int> SUMGOutlinerDetailsPropertyRow::GetIntValue() const
{
	if (ItemData->PropertyValue.Int)
	{
		return ItemData->PropertyValue.Int();
	}
	return 0;
}

TOptional<float> SUMGOutlinerDetailsPropertyRow::GetFloatValue() const
{
	if (ItemData->PropertyValue.Float)
	{
		return ItemData->PropertyValue.Float();
	}
	return 0.0f;
}

bool SUMGOutlinerDetailsPropertyRow::GetBoolValue() const
{
	if (ItemData->PropertyValue.Bool)
	{
		return ItemData->PropertyValue.Bool();
	}
	return false;
}

ECheckBoxState SUMGOutlinerDetailsPropertyRow::GetCheckBoxStateForBoolValue() const
{
	if (ItemData->PropertyValue.Bool)
	{
		return ItemData->PropertyValue.Bool() ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
	}
	return ECheckBoxState::Unchecked;
}

FString SUMGOutlinerDetailsPropertyRow::GetStringValue() const
{
	if (ItemData->PropertyValue.String)
	{
		return ItemData->PropertyValue.String();
	}
	return TEXT("");
}

FText SUMGOutlinerDetailsPropertyRow::GetTextForStringValue() const
{
	if (ItemData->PropertyValue.String)
	{
		return FText::FromString(ItemData->PropertyValue.String());
	}
	return FText::GetEmpty();
}

TOptional<FVector2f> SUMGOutlinerDetailsPropertyRow::GetVector2fValue() const
{
	if (ItemData->PropertyValue.Vector2f)
	{
		return ItemData->PropertyValue.Vector2f();
	}
	return FVector2f::ZeroVector;
}

TOptional<FVector2d> SUMGOutlinerDetailsPropertyRow::GetVector2dValue() const
{
	if (ItemData->PropertyValue.Vector2d)
	{
		return ItemData->PropertyValue.Vector2d();
	}
	return FVector2d::ZeroVector;
}

TOptional<FVector3f> SUMGOutlinerDetailsPropertyRow::GetVector3fValue() const
{
	if (ItemData->PropertyValue.Vector3f)
	{
		return ItemData->PropertyValue.Vector3f();
	}
	return FVector3f::ZeroVector;
}

TOptional<FVector3d> SUMGOutlinerDetailsPropertyRow::GetVector3dValue() const
{
	if (ItemData->PropertyValue.Vector3d)
	{
		return ItemData->PropertyValue.Vector3d();
	}
	return FVector3d::ZeroVector;
}

#undef LOCTEXT_NAMESPACE
