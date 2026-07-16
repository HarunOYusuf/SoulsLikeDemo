// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class SoulsLikeDemo : ModuleRules
{
	public SoulsLikeDemo(ReadOnlyTargetRules Target) : base(Target)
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
            "Niagara"
        });

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"SoulsLikeDemo",
			"SoulsLikeDemo/Variant_Platforming",
			"SoulsLikeDemo/Variant_Platforming/Animation",
			"SoulsLikeDemo/Variant_Combat",
			"SoulsLikeDemo/Variant_Combat/AI",
			"SoulsLikeDemo/Variant_Combat/Animation",
			"SoulsLikeDemo/Variant_Combat/Gameplay",
			"SoulsLikeDemo/Variant_Combat/Interfaces",
			"SoulsLikeDemo/Variant_Combat/UI",
			"SoulsLikeDemo/Variant_SideScrolling",
			"SoulsLikeDemo/Variant_SideScrolling/AI",
			"SoulsLikeDemo/Variant_SideScrolling/Gameplay",
			"SoulsLikeDemo/Variant_SideScrolling/Interfaces",
			"SoulsLikeDemo/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
