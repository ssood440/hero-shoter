using UnrealBuildTool;

public class RelayUEEditorTarget : TargetRules
{
    public RelayUEEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("RelayUE");
    }
}
