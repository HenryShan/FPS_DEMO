// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class FPS_DEMO : ModuleRules
{
	public FPS_DEMO(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"SlateCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"FPS_DEMO",
			"FPS_DEMO/Variant_Horror",
			"FPS_DEMO/Variant_Horror/UI",
			"FPS_DEMO/Variant_Shooter",
			"FPS_DEMO/Variant_Shooter/AI",
			"FPS_DEMO/Variant_Shooter/UI",
			"FPS_DEMO/Variant_Shooter/Weapons"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
