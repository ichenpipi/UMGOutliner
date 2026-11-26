// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#include "UMGOutlinerCommands.h"

#define LOCTEXT_NAMESPACE "UMGOutlinerEditorModule"

void FUMGOutlinerCommands::RegisterCommands()
{
	UI_COMMAND(PluginAction, "UMGOutliner", "Execute UMGOutliner action", EUserInterfaceActionType::Button, FInputChord());
}

#undef LOCTEXT_NAMESPACE
