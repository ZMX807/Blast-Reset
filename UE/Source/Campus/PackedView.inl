// Surface buffers belong to the component so visibility and device changes
// may always create a fresh proxy. The older procedural draw path remains
// available with -DynamicDraw for comparison and compatibility testing.
#include "CachedView.inl"
FBoxSphereBounds UCampusView::CalcBounds(const FTransform& xf)const{
 if(!SurfaceBox.IsValid)return FBoxSphereBounds(xf.GetLocation(),V::ZeroVector,0.);
 return FBoxSphereBounds(SurfaceBox).TransformBy(xf);
}
FPrimitiveSceneProxy* UCampusView::CreateSceneProxy(){
 if(Pixels.IsEmpty()||Faces.IsEmpty())return nullptr;
 if(UseCachedCampusDraws()){
  UMaterialInterface* surface=GetMaterial(0);
  if(!surface)surface=UMaterial::GetDefaultMaterial(MD_Surface);
  return new FCachedCampusProxy(this,surface);
 }
 auto* part=GetProcMeshSection(0);if(!part)return nullptr;
 auto& wide=part->ProcVertexBuffer;
 wide.SetNum(Pixels.Num());
 for(int32 k=0;k<Pixels.Num();k++){
  const auto& v=Pixels[k];auto& out=wide[k];
  out.Position=V(v.Position);out.Normal=V(v.Normal);out.UV0=FVector2D(v.UV);out.Color=v.Color;
 }
 part->ProcIndexBuffer=MoveTemp(Faces);
 auto* scene=Super::CreateSceneProxy();
 Faces=MoveTemp(part->ProcIndexBuffer);
 wide.Empty();
 return scene;
}
void UCampusView::BeginSurface(int32 count,int32 indices){
 SurfaceBox.Init();
 Pixels.Reset(count);Faces.Reset(indices);
}
void UCampusView::EndSurface(){
 if(!UseCachedCampusDraws()){
  if(!GetProcMeshSection(0))SetProcMeshSection(0,FProcMeshSection());
  GetProcMeshSection(0)->SectionLocalBox=SurfaceBox;
 }
 UpdateBounds();
 MarkRenderTransformDirty();
 MarkRenderStateDirty();
}
static void AppendDisplay(UCampusView* view,const FSurface& f,V offset,int appearance,V pivot=V::ZeroVector){
 uint32 start=view->Pixels.Num();
 for(int j=0;j<f.Pt.Num();j++){
  const V local=f.Pt[j]-pivot,p=local+offset,n=f.Norm[j].GetAbs();
  C ink=f.Col[j];FVector2f uv;
  if(appearance==2)uv=FVector2f((p.X*.81+p.Y*.574+p.Z*.181)/263.,(p.Z*.83+p.X*.517-p.Y*.536)/263.);
  else{
   double step=appearance==3?278.:appearance==1?465.:345.;
   uv=FVector2f((n.X>n.Y&&n.X>n.Z?p.Y:p.X)/step,(n.Z>n.X&&n.Z>n.Y?p.Y:p.Z)/step);
  }
  if(appearance==1){
   bool glass=ink.B>.035f&&ink.B>ink.R*1.37f&&ink.B>ink.G*.97f&&ink.R<.20f;
   ink.A=glass?(n.Z<.45?.62f:.12f):0.f;
  }
  view->Pixels.Add({FVector3f(local),FVector3f(f.Norm[j]),uv,ink.ToFColor(false)});
  view->SurfaceBox+=local;
 }
 for(int32 i:f.Ind)view->Faces.Add(start+i);
}
