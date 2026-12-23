using UnrealBuildTool;
public class Campus : ModuleRules {
 public Campus(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","ProceduralMeshComponent","ImageWrapper","ImageCore","RenderCore","RHI","PhysicsCore","Slate","SlateCore","Projects","AudioMixer","GeometryCore","ApplicationCore"});
 }
}
