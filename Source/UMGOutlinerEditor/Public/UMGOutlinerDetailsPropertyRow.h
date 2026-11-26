// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#pragma region FUMGOutlinerDetailsPropertyItem

class FUMGOutlinerDetailsPropertyItem : public TSharedFromThis<FUMGOutlinerDetailsPropertyItem>
{
public:
	enum EPropertyType
	{
		Int,
		Float,
		Bool,
		String,
		Vector2f,
		Vector2d,
		Vector3f,
		Vector3d,
	};

	struct FPropertyValue
	{
		TFunction<int()> Int;
		TFunction<float()> Float;
		TFunction<bool()> Bool;
		TFunction<FString()> String;
		TFunction<FVector2f()> Vector2f;
		TFunction<FVector2d()> Vector2d;
		TFunction<FVector3f()> Vector3f;
		TFunction<FVector3d()> Vector3d;
	};

	// using FPropertyValueVariant = TVariant<
	// 	TFunction<int()>,
	// 	TFunction<float()>,
	// 	TFunction<bool()>,
	// 	TFunction<FVector2f()>,
	// 	TFunction<FVector2d()>,
	// 	TFunction<FVector3f()>,
	// 	TFunction<FVector3d()>
	// >;

	// union FPropertyValueUnion
	// {
	// 	TFunction<int()> Int;
	// 	TFunction<float()> Float;
	// 	TFunction<bool()> Bool;
	// 	TFunction<FVector2d()> Vector2d;
	// 	TFunction<FVector3d()> Vector3d;
	// };

public:
	FString PropertyName;

	FString PropertyToolTip;

	EPropertyType PropertyType;

	FPropertyValue PropertyValue;

	FUMGOutlinerDetailsPropertyItem(const FString& InName, const EPropertyType InType, const FPropertyValue& InValue)
		: PropertyName(InName),
		  PropertyType(InType),
		  PropertyValue(InValue)
	{
	}

	FUMGOutlinerDetailsPropertyItem(const FString& InName, const FString& InToolTip, const EPropertyType InType, const FPropertyValue& InValue)
		: PropertyName(InName),
		  PropertyToolTip(InToolTip),
		  PropertyType(InType),
		  PropertyValue(InValue)
	{
	}
};

#pragma endregion FUMGOutlinerDetailsPropertyItem

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#pragma region SUMGOutlinerDetailsPropertyRow

class SUMGOutlinerDetailsPropertyRow : public STableRow<TSharedPtr<FUMGOutlinerDetailsPropertyItem>>
{
public:
	SLATE_BEGIN_ARGS(SUMGOutlinerDetailsPropertyRow)
		{
		}

	SLATE_END_ARGS()

public:
	virtual ~SUMGOutlinerDetailsPropertyRow() override
	{
	};

	void Construct(
		const FArguments& InArgs,
		const TSharedPtr<FUMGOutlinerDetailsPropertyItem>& InItemData,
		const TSharedRef<STableViewBase>& InTableView
	);

private:
	FSlateColor GetBackgroundColor() const;

	float GetNameColumnSize() const;
	void OnNameColumnResized(const float InFillPercent);
	float GetValueColumnWidth() const;
	void OnValueColumnResized(float InFillPercent);
	float GetRightColumnWidth() const;
	void OnRightColumnResized(float InFillPercent);

	FText GetNameText() const;
	FText GetToolTipText() const;

	TSharedPtr<SWidget> GetNameView() const;
	TSharedPtr<SWidget> GetValueView() const;

	TOptional<int> GetIntValue() const;
	TOptional<float> GetFloatValue() const;
	bool GetBoolValue() const;
	ECheckBoxState GetCheckBoxStateForBoolValue() const;
	FString GetStringValue() const;
	FText GetTextForStringValue() const;
	TOptional<FVector2f> GetVector2fValue() const;
	TOptional<FVector2d> GetVector2dValue() const;
	TOptional<FVector3f> GetVector3fValue() const;
	TOptional<FVector3d> GetVector3dValue() const;

private:
	TSharedPtr<FUMGOutlinerDetailsPropertyItem> ItemData;

private:
	static float CachedNameColumnSize;
};

#pragma endregion SUMGOutlinerDetailsPropertyRow
