using UnrealBuildTool;
public class CampusTarget : TargetRules
{
 public CampusTarget(TargetInfo Target):base(Target){
  Type=TargetType.Game; DefaultBuildSettings=BuildSettingsVersion.V8;IncludeOrderVersion=EngineIncludeOrderVersion.Unreal5_9; ExtraModuleNames.Add("Campus");
 }
}
