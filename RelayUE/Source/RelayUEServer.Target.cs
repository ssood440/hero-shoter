using UnrealBuildTool;

public class RelayUEServerTarget : TargetRules
{
    public RelayUEServerTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Server;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("RelayUE");
    }
}
