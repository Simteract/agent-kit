// (c) Simteract 2025

using UnrealBuildTool;

public class AgentKitToolset : ModuleRules
{
	public AgentKitToolset(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"ApplicationCore",
				"Core",
				"CoreUObject",
				"Engine",
				"ImageCore",
				"InputCore",
				"Slate",
				"SlateCore",
				"UnrealEd",
				"EnhancedInput",
				"PhysicsCore",
				"ToolsetRegistry",
			}
		);
	}
}
