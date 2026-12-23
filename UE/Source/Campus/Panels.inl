#pragma once
#include "sl_split7.inl"
#include "sl_hull7.inl"
// One node is an actual piece of the model. Intact nodes share a draw component.
static bool Structure(int g){
 return (g>=1 && g<=11)||g==18||g==19||g==22||g==24||(g>=26&&g<=44&&g!=42);
}
static double VisibleArea(const FSurface& surf){
 double area=0;
 for(int k=0;k+2<surf.Ind.Num();k+=3){
  V a=surf.Pt[surf.Ind[k]],b=surf.Pt[surf.Ind[k+1]],c=surf.Pt[surf.Ind[k+2]];
  area+=(b-a).Cross(c-a).Size();
 }
 return area*.5;
}
static void UploadSurface(Mesh* model,const FSurface& f,V offset=V::ZeroVector,int appearance=0){
 if(auto* view=Cast<UCampusView>(model)){
  view->BeginSurface(f.Pt.Num(),f.Ind.Num());
  AppendDisplay(view,f,offset,appearance);view->EndSurface();return;
 }
 if(f.Ind.Num()==0){model->ClearAllMeshSections();return;}
 TArray<FVector2D> uv;uv.Reserve(f.Pt.Num());
 TArray<C> skin;
 if(appearance==1)skin=f.Col;
 for(int k=0;k<f.Pt.Num();k++){
  const V p=f.Pt[k]+offset,n=f.Norm[k].GetAbs();
  if(appearance==2){
   uv.Emplace((p.X*.81+p.Y*.574+p.Z*.181)/263.,(p.Z*.83+p.X*.517-p.Y*.536)/263.);
  }else{
   double step=appearance==3?278.:appearance==1?465.:345.;
   uv.Emplace((n.X>n.Y&&n.X>n.Z?p.Y:p.X)/step,(n.Z>n.X&&n.Z>n.Y?p.Y:p.Z)/step);
  }
  if(appearance==1){
   const auto col=f.Col[k];
   // Alpha is a glazing mask, derived from the model's authored blue glass.
   const bool window=col.B>.035f&&col.B>col.R*1.37f&&col.B>col.G*.97f&&col.R<.20f;
   skin[k].A=window?(n.Z<.45?.62f:.12f):0.f;
  }
 }
 model->CreateMeshSection_LinearColor(0,f.Pt,f.Ind,f.Norm,uv,appearance==1?skin:f.Col,{},false,false);
}
struct FTile {
 int Tag=0,Role=0,Batch=0;
 FBox Bounds{ForceInit},Core{ForceInit};
 Mesh* Model=nullptr;UBoxComponent* Fixed=nullptr;
 FSurface Data;
 TUniquePtr<FSurface> Saved;
 TArray<int32> Neighbours;
 double Area=0.,Strength=1.,Base=0.,Support=0.,OriginalSide=0.,Side=1.;
 bool Root=false,Queued=false,Connected=false;
 int32 Local=0;int ImpactCount=0;
 bool Main()const{return Role==1||Role==2;}
 bool Live()const{return Data.Ind.Num()>0&&!Queued;}
 void Commit(){Bounds=Data.Pt.Num()?FBox(Data.Pt):FBox(ForceInit);}
 void Hold(){if(!Saved)Saved=MakeUnique<FSurface>(MoveTemp(Data));}
};
struct FScreenBatch {
 Mesh* Model=nullptr;
 FBox FullBounds{ForceInit};
 TArray<int32> Members;
 bool Dirty=true,Distant=false;
 TUniquePtr<FSurface> Far,Pristine;
 int Tag=0;
 void Draw(const TArray<FTile>& tiles){
  if(!Dirty)return;Dirty=false;
  // Broad phase must use the near mesh even when low-detail leaves are on screen.
  FullBounds=FBox(ForceInit);
  for(int id:Members)if(tiles[id].Bounds.IsValid)FullBounds+=tiles[id].Bounds;
  if(FullBounds.IsValid)FullBounds=FullBounds.ExpandBy(1.);
  int appearance=Structure(Tag)?1:(Tag==15||Tag==16)?2:0;
  if(Distant&&Far){UploadSurface(Model,*Far,V::ZeroVector,2);return;}
  if(Members.Num()==1){UploadSurface(Model,tiles[Members[0]].Data,V::ZeroVector,appearance);return;}
  int nv=0,nt=0;
  for(int j:Members){nv+=tiles[j].Data.Pt.Num();nt+=tiles[j].Data.Ind.Num();}
  if(auto* view=Cast<UCampusView>(Model)){
   view->BeginSurface(nv,nt);
   for(int j:Members)AppendDisplay(view,tiles[j].Data,V::ZeroVector,appearance);
   view->EndSurface();return;
  }
  FSurface g;g.Pt.Reserve(nv);g.Norm.Reserve(nv);g.Col.Reserve(nv);g.Ind.Reserve(nt);
  for(int j:Members){
   auto& src=tiles[j].Data;
   int bias=g.Pt.Num();
   g.Pt.Append(src.Pt);g.Norm.Append(src.Norm);g.Col.Append(src.Col);
   for(int a:src.Ind)g.Ind.Add(a+bias);
  }
  UploadSurface(Model,g,V::ZeroVector,appearance);
 }
};
struct FSeam {
 int Left=0,Right=0;
 V Mid=V::ZeroVector,Span=V::ZeroVector;
 unsigned int Mask=31;
};
struct FBuildingRun {
 FBox Bounds{ForceInit};
 TArray<int32> Indices;
 TArray<FSeam> Seams;
 bool Active=false;
 int Lost=0,Severed=0;
};
struct FTarget {
 V Pos=V::ZeroVector,Normal=V::UpVector,Ray=V::ForwardVector;
 int Tag=0,BodyID=-1,TileID=-1;double Radius=400;bool Wide=false,Crown=false,Automatic=false;
 // The manual spectacle has its own interaction. The smaller automated cloud
 // never borrows its terrain changes or additional rigid-body work.
 bool Giant=false,Handheld=false;
 int Grade=1;
};
struct FRelease {
 int Index;
 double Due;
 FTarget From;
 bool Direct=false;
};
struct FChunk {
 int Tag=0,Generation=0,Role=0;
 FSurface Geometry;
 FBox LocalBounds{ForceInit};
 UPrimitiveComponent* Body=nullptr;
 Mesh* Visual=nullptr;
 double Born=0,NextSound=0,NextBreak=0;
 bool Supported=false;
 double Still=0.,LastTouch=-999.;
 V Sample=V::ZeroVector,Observed=V::ZeroVector;
 FQuat Turn=FQuat::Identity;
 double Measure=-1.,Quiet=0.;
 bool Damp=false,Resting=false,Traced=false,Muted=false,CanSweep=false,Sweeping=false;
 V Started=V::ZeroVector;
 int HullN=0;
 TArray<V> Shape;
 double CheckHeight=0.;
};
struct FContactEvent {
 int Id=0,Peer=-1,Panel=-1;
 V At=V::ZeroVector;
 double Speed=0;
};
struct FStoneDust {
 Mesh* Card=nullptr;
 UMaterialInstanceDynamic* Ink=nullptr;
 V Pos=V::ZeroVector,Drift=V::ZeroVector;
 double Start=-100,Spin=0,Scale=0,Duration=0;
};
struct FWaveMark {
 V Aim=V::ZeroVector;
 double Due=0,Radius=0;
};
