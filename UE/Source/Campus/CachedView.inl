// Only topology/appearance changes invalidate this draw. GPU Scene tracks the
// transforms of moving bodies independently of their vertex and index buffers.
// No pointers to gameplay arrays survive construction on the game thread.
#include "PrimitiveSceneProxy.h"
#include "PrimitiveViewRelevance.h"
#include "SceneInterface.h"
#include "SceneView.h"
#include "StaticMeshResources.h"
#include "DynamicMeshBuilder.h"
#include "Materials/Material.h"
#include "Materials/MaterialRenderProxy.h"

class FCachedCampusProxy final : public FPrimitiveSceneProxy {
 FStaticMeshVertexBuffers Buffers;
 FDynamicMeshIndexBuffer32 Index;
 FLocalVertexFactory Factory;
 FMaterialRenderProxy* const Skin;
 const FMaterialRelevance Passes;
 const int32 PointCount,TriangleCount;
public:
 FCachedCampusProxy(UCampusView* view,UMaterialInterface* material)
  :FPrimitiveSceneProxy(view),Factory(GetScene().GetFeatureLevel(),"FCachedCampusProxy"),
   Skin(material->GetRenderProxy()),Passes(view->GetMaterialRelevance(GetScene().GetShaderPlatform())),
   PointCount(view->Pixels.Num()),TriangleCount(view->Faces.Num()/3) {
  TArray<FDynamicMeshVertex> vertices;
  vertices.Reserve(PointCount);
  // The four opaque surface materials only read UV0 and vertex colour.
  // Keep the handedness of the procedural mesh tangent frame.
  const FVector3f axis(1,0,0);
  for(const FCampusVertex& v:view->Pixels)
   vertices.Emplace(v.Position,axis,v.Normal,v.UV,v.Color);
  Buffers.InitFromDynamicVertex(&Factory,vertices,1);
  Index.Indices=view->Faces;
  BeginInitResource(&Index);
 }
 ~FCachedCampusProxy() override {
  Factory.ReleaseResource();
  Index.ReleaseResource();
  Buffers.ColorVertexBuffer.ReleaseResource();
  Buffers.StaticMeshVertexBuffer.ReleaseResource();
  Buffers.PositionVertexBuffer.ReleaseResource();
 }
 SIZE_T GetTypeHash()const override {
  static uint8 tag;
  return reinterpret_cast<SIZE_T>(&tag);
 }
 uint32 GetMemoryFootprint()const override {
  return uint32(sizeof(*this)+GetAllocatedSize()+Index.Indices.GetAllocatedSize()+
   size_t(PointCount)*(sizeof(FVector3f)+sizeof(FColor)+12));
 }
 bool CanBeOccluded()const override {return !Passes.bDisableDepthTest;}
 FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view)const override {
  FPrimitiveViewRelevance flags;
  flags.bDrawRelevance=IsShown(view);
  flags.bShadowRelevance=IsShadowCast(view);
  flags.bStaticRelevance=true;
  flags.bRenderInMainPass=ShouldRenderInMainPass();
  flags.bRenderCustomDepth=ShouldRenderCustomDepth();
  flags.bUsesLightingChannels=GetLightingChannelMask()!=GetDefaultLightingChannelMask();
  Passes.SetPrimitiveViewRelevance(flags);
  flags.bVelocityRelevance=DrawsVelocity()&&flags.bOpaque&&flags.bRenderInMainPass;
  return flags;
 }
 void DrawStaticElements(FStaticPrimitiveDrawInterface* list)override {
  FMeshBatch mesh;
  mesh.MaterialRenderProxy=Skin;
  mesh.VertexFactory=&Factory;
  mesh.ReverseCulling=IsLocalToWorldDeterminantNegative();
  mesh.LODIndex=0;
  mesh.DepthPriorityGroup=SDPG_World;
  mesh.Type=PT_TriangleList;
  auto& slice=mesh.Elements[0];
  slice.IndexBuffer=&Index;
  slice.NumPrimitives=TriangleCount;
  slice.MinVertexIndex=0;
  slice.MaxVertexIndex=PointCount-1;
  slice.FirstIndex=0;
  list->DrawMesh(mesh,1.f);
 }
};
static bool UseCachedCampusDraws(){
 static const bool enabled=!FParse::Param(FCommandLine::Get(),TEXT("DynamicDraw"));
 return enabled;
}
