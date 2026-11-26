// Copyright (c) 2026 ichenpipi
// SPDX-License-Identifier: MIT

using UnrealBuildTool;

public class UMGOutlinerEditor : ModuleRules
{
	public UMGOutlinerEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDefinitions.AddRange(
			new string[]
			{
				// ... add public definitions here ...
				"WITH_UMGOUTLINER=1",
			}
		);

		PublicIncludePaths.AddRange(
			new string[]
			{
				// ... add public include paths required here ...
			}
		);

		PrivateIncludePaths.AddRange(
			new string[]
			{
				// ... add other private include paths required here ...
			}
		);

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"UMG",
				// ... add other public dependencies that you statically link with here ...
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				// ... add private dependencies that you statically link with here ...
				"Projects",
				"InputCore",
				"UnrealEd",
				"ToolMenus",
				"Core",
				"CoreUObject",
				"Engine",
				"EditorStyle",
				"Slate",
				"SlateCore",
				"UMG",
				"UMGEditor",
				"DetailCustomizations",
				"ApplicationCore",
				"DeveloperSettings",
				"LevelEditor",
			}
		);

		DynamicallyLoadedModuleNames.AddRange(
			new string[]
			{
				// ... add any modules that your module loads dynamically here ...
			}
		);
	}
}
