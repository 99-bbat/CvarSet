// Copyright (c) 2026. All Rights Reserved.

using UnrealBuildTool;

public class CvarSet : ModuleRules
{
	public CvarSet(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine"
			}
		);

		// Intentionally no dependency on the ConsoleVariablesEditor plugin: its runtime module ships
		// editor-only binaries, so nothing in this plugin may link against it. The import helper reads
		// the collection asset through reflection instead.
	}
}
