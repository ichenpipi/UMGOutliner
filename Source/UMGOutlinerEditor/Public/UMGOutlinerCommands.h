// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

#pragma once

#include "CoreMinimal.h"
#include "Framework/Commands/Commands.h"
#include "UMGOutlinerStyle.h"

class FUMGOutlinerCommands : public TCommands<FUMGOutlinerCommands>
{
public:
	FUMGOutlinerCommands():
		TCommands<FUMGOutlinerCommands>(
			TEXT("UMGOutliner"),
			NSLOCTEXT("Contexts", "UMGOutliner", "UMGOutliner Plugin"),
			NAME_None, FUMGOutlinerStyle::GetStyleSetName()
		)
	{
	}

	// TCommands<> interface
	virtual void RegisterCommands() override;

public:
	TSharedPtr<FUICommandInfo> PluginAction;
};
