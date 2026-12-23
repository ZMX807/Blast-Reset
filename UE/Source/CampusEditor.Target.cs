using UnrealBuildTool;
public class CampusEditorTarget : TargetRules
{
 public CampusEditorTarget(TargetInfo Target):base(Target){
  Type=TargetType.Editor; DefaultBuildSettings=BuildSettingsVersion.V8;IncludeOrderVersion=EngineIncludeOrderVersion.Unreal5_9; ExtraModuleNames.Add("Campus");
 }
}
