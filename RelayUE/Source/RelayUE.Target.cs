using UnrealBuildTool;

public class RelayUETarget : TargetRules
{
    public RelayUETarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("RelayUE");
    }
}
