// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#include "UMGOutlinerEditorSettings.h"

#define LOCTEXT_NAMESPACE "UMGOutlinerEditorModule"

FName UUMGOutlinerEditorSettings::GetCategoryName() const
{
	return FName(TEXT("Plugins"));
}

FText UUMGOutlinerEditorSettings::GetSectionText() const
{
	return LOCTEXT("SettingsSectionText", "UMG Outliner");
}

#undef LOCTEXT_NAMESPACE
