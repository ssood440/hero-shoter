using UnrealBuildTool;

public class RelayUE : ModuleRules
{
    public RelayUE(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "Sockets", "AIModule", "OnlineSubsystem", "OnlineSubsystemEOS" });
    }
}
