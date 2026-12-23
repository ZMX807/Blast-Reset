// One transient vertex buffer per blend mode/local depth layer. No new
// component or parameter object is allocated when an effect begins.
struct FSheetElement{
 V Pos,Across,Up;
 C Tint;
 double Sort;
 float Gain,Frame;
};
struct FCloudSheet{
 Mesh* Draw=nullptr;
 TArray<FSheetElement> Entries;
 TArray<V> Points;
 TArray<C> Colours;
 TArray<FVector2D> Base,Next,Params;
 int Style=0,Used=0;
 void Setup(Mesh* mesh,int kind,int cap){
  Draw=mesh;Style=kind;
  Entries.Reserve(cap);Points.Init(V::ZeroVector,cap*4);
  Base.SetNumZeroed(cap*4);Next.SetNumZeroed(cap*4);Params.SetNumZeroed(cap*4);Colours.Init(C(0,0,0,0),cap*4);
  TArray<int32> faces;faces.Reserve(cap*6);
  for(int j=0;j<4*cap;j+=4)faces.Append({j,j+1,j+2,j+2,j+3,j});
  Draw->SetCastShadow(false);Draw->SetVisibility(false);
  Draw->CreateMeshSection_LinearColor(0,Points,faces,{},Base,Next,Params,{},Colours,{},false,false);
 }
 void Push(V pos,FRotator face,double w,double h,C tint,double alpha,double anim,double distance){
  if(Entries.Num()*4>=Points.Num())return;
  float gain=FMath::Max(.00001f,tint.GetMax());
  tint*=1.f/gain;tint.A=float(sat(alpha));
  FQuat rot(face);
  Entries.Add({pos,rot.RotateVector(V(0,w*.5,0)),rot.RotateVector(V(0,0,h*.5)),tint,distance,gain,float(sat(anim))});
 }
 void Finish(V center){
  if(!Draw)return;
  if(Entries.IsEmpty()){if(Draw->IsVisible())Draw->SetVisibility(false);return;}
  if(Style!=1)Entries.Sort([](auto& a,auto& b){return a.Sort>b.Sort;});
  int n=0;
  const float scale=Style>=2?.2495f:1.f;
  auto offset=[](int id){return FVector2D(.00025+.25*(id%4),.00025+.25*(id/4));};
  for(auto& p:Entries){
   auto q=p.Pos-center;
   float cycle=p.Frame*(Style==3?15.f:15.99f);
   int slot=int(cycle);
   FVector2D a=Style>=2?offset(slot):FVector2D::ZeroVector,b=Style==3?offset(FMath::Min(slot+1,15)):a;
   Points[n]=q-p.Across+p.Up;Points[n+1]=q+p.Across+p.Up;
   Points[n+2]=q+p.Across-p.Up;Points[n+3]=q-p.Across-p.Up;
   for(int k=0;k<4;k++){
    FVector2D uv((k==1||k==2)?scale:0,k>=2?scale:0);
    Base[n+k]=a+uv;Next[n+k]=b+uv;
    Params[n+k]=FVector2D(cycle-slot,p.Gain);Colours[n+k]=p.Tint;
   }
   n+=4;
  }
  for(int j=n;j<Used;j++){Points[j]=V::ZeroVector;Colours[j].A=0;}
  Used=n;Entries.Reset();
  Draw->SetWorldLocation(center);
  Draw->UpdateMeshSection_LinearColor(0,Points,{},Base,Next,Params,{},Colours,{},false);
  if(!Draw->IsVisible())Draw->SetVisibility(true);
 }
};
struct FSheetSet{
 FCloudSheet Planes[6];
 bool Large=false;
 bool Enabled=false;
 void Push(int style,V origin,V eye,V pos,FRotator face,double w,double h,C tint,double alpha,double anim){
  double dist=V::DistSquared(eye,pos);
  if(style==0&&dist<V::DistSquared(eye,origin))style=4;
  if(Large&&style==3){
   // Ease hot billows crossing the front of the darker cloud so that an
   // orbit cannot instantaneously hide the whole fire core behind one sheet.
   V sight=(eye-origin).GetSafeNormal2D();
   double near=smooth(.52+V::DotProduct(pos-origin,sight)/FMath::Max(w*.83,1.));
   if(near>.006)Planes[5].Push(pos,face,w,h,tint,alpha*near,anim,dist);
   alpha*=1.-near;
   if(alpha<.005)return;
  }
  Planes[style].Push(pos,face,w,h,tint,alpha,anim,dist);
 }
 void Finish(V center){if(Enabled)for(auto& sheet:Planes)sheet.Finish(center);}
 void Hide(){if(Enabled)for(auto& sheet:Planes){sheet.Entries.Reset();if(sheet.Draw&&sheet.Draw->IsVisible())sheet.Draw->SetVisibility(false);}}
};
