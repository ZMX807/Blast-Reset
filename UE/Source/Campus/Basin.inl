// This is a sculpted miniature. The bowl, raised lip and colours are art
// direction, expressed relative to the thickness of the model's display base.
namespace SLTerrain {
constexpr int Grid=18,Stride=Grid+1,Step=156,Width=Grid*Step,Extent=24;
static FIntPoint Node(V p){return {FMath::FloorToInt32(p.X/Step),FMath::FloorToInt32(p.Y/Step)};}
static FIntPoint Patch(FIntPoint node){return {FMath::FloorToInt32(double(node.X)/Grid),FMath::FloorToInt32(double(node.Y)/Grid)};}
}
double FTableau::FloorAt(const V& p)const{
 if(BasinTiles.IsEmpty())return 14.;
 using namespace SLTerrain;
 const FIntPoint node=Node(p);
 if(!BasinTiles.Contains(Patch(node)))return 14.;
 auto z=[&](int a,int b){const auto* q=Topography.Find(node+FIntPoint(a,b));return q?double(q->Z):14.;};
 const double x=p.X/Step-node.X,y=p.Y/Step-node.Y;
 // Same diagonal as the actual triangle pair, including at patch boundaries.
 if(x+y<=1.)return z(0,0)*(1.-x-y)+z(1,0)*x+z(0,1)*y;
 return z(1,1)*(x+y-1.)+z(1,0)*(1.-y)+z(0,1)*(1.-x);
}
void FTableau::RefillRow(int x){
 using namespace SLTerrain;
 auto& row=FlatRows.FindOrAdd(x);
 for(auto* component:row){BasinContacts.Remove(component);component->DestroyComponent();}
 row.Reset();
 int y=-Extent;
 while(y<Extent){
  if(BasinTiles.Contains(FIntPoint(x,y))){++y;continue;}
  int start=y;
  while(y<Extent&&!BasinTiles.Contains(FIntPoint(x,y)))++y;
  auto* floor=BoxAt(V((x+.5)*SLTerrain::Width,(start+y)*.5*SLTerrain::Width,-490.),
   V(SLTerrain::Width*.5,SLTerrain::Width*(y-start)*.5,504.),true);
  floor->SetPhysMaterialOverride(Gravel);row.Add(floor);BasinContacts.Add(floor);
 }
}
void FTableau::RefreshLand(FIntPoint key){
 using namespace SLTerrain;
 auto& tile=BasinTiles.FindChecked(key);
 const auto& board=Houses[12].Bounds;
 auto& face=tile.Display;
 face.Pt.Reset(Stride*Stride);face.Ind.Reset(Grid*Grid*6);
 face.Norm.Reset(Stride*Stride);face.Col.Reset(Stride*Stride);
 TArray<V> points;points.Reserve(Stride*Stride);
 TArray<int32> indices;indices.Reserve(Grid*Grid*6);
 float blend[Stride*Stride];
 const FIntPoint lower=key*Grid;
 auto height=[&](FIntPoint at){auto* q=Topography.Find(at);return q?q->Z:14.f;};
 for(int y=0;y<=Grid;y++)for(int x=0;x<=Grid;x++){
  const FIntPoint i=lower+FIntPoint(x,y);
  const auto* sample=Topography.Find(i);
  FLoam q=sample?*sample:FLoam();
  V p(i.X*Step,i.Y*Step,q.Z);
  points.Add(p);
  blend[x+y*Stride]=q.Blend;
  V n=V(height(i-FIntPoint(1,0))-height(i+FIntPoint(1,0)),
        height(i-FIntPoint(0,1))-height(i+FIntPoint(0,1)),Step*2).GetSafeNormal();
  // Feather the unmodified border underneath the existing paving.
  p.Z-=76.*(1.-q.Blend);
  p.X=FMath::Clamp(p.X,board.Min.X+14.,board.Max.X-14.);
  p.Y=FMath::Clamp(p.Y,board.Min.Y+14.,board.Max.Y-14.);
  float value=q.Shade;
  C soil=FMath::Lerp(C(.022f,.019f,.019f),C(.346f,.203f,.105f),value);
  const float band=FMath::PerlinNoise2D(FVector2D(p.X*.00139+q.Z*.0243,p.Y*.0021));
  soil*=.86f+band*.41f;
  soil.A=1.f;face.Add({p,n,soil});
 }
 for(int y=0;y<Grid;y++)for(int x=0;x<Grid;x++){
  int a=x+y*Stride,b=a+1,c=a+Stride,d=c+1;
  const int32 seq[]={a,c,b,b,c,d};
  indices.Append(seq,6);
  if(blend[a]+blend[b]+blend[c]+blend[d]>.001f)face.Ind.Append(seq,6);
 }
 // Small angular facets remain in the same surface draw. Their shape and
 // colour are stable across edits and follow the lip of the actual bowl.
 for(int y=0;y<Grid;y++)for(int x=0;x<Grid;x++){
  const FIntPoint i=lower+FIntPoint(x,y);const auto* soil=Topography.Find(i);
  if(!soil||soil->Shale<.065f||soil->Blend<.53f)continue;
  FRandomStream rng(uint32(i.X)*19879u^uint32(i.Y)*6151u^0xf4709u);
  const int base=x+y*Stride;V center=face.Pt[base];
  if(center.X<=board.Min.X+110||center.Y<=board.Min.Y+110||center.X>=board.Max.X-110||center.Y>=board.Max.Y-110)continue;
  if(rng.FRand()>(.09+.53*soil->Shale)*(Quality<2?.39:Quality<4?.74:1.))continue;
  const V normal=face.Norm[base];
  V u,v;normal.FindBestAxisVectors(u,v);
  const double angle=rng.FRand()*PI;
  const V axis=u*cos(angle)+v*sin(angle),cross=normal.Cross(axis);
  const int count=Quality>=3&&rng.FRand()>.67?3:1;
  for(int j=0;j<count;j++){
   double length=rng.FRandRange(14.f,92.f)*(.35+.83*soil->Shale)*(j?.48:1.);
   double width=length*rng.FRandRange(.31f,.91f);
   V mid=center+axis*rng.FRandRange(-55.f,55.f)+cross*rng.FRandRange(-57.f,57.f)-normal*4.;
   V top=mid+normal*(length*rng.FRandRange(.24f,.75f))+axis*length*.19;
   const V foot=mid-normal*length*.31;
   V pointsB[]={mid+axis*length,mid+cross*width-axis*length*.13,mid-axis*length*.80,mid-cross*width};
   C tint=(rng.FRand()<.24?C(.257f,.235f,.196f):C(.158f,.103f,.064f))*rng.FRandRange(.49f,1.65f);
   auto triangle=[&](V a,V b,V c,float shade){
    V n=(c-a).Cross(b-a).GetSafeNormal();
    if(n.Dot(a-mid)<0.){Swap(b,c);n=-n;}
    C cc=tint*shade;cc.A=1.f;
    face.Tri({a,n,cc},{b,n,cc*.88f},{c,n,cc*1.05f});
   };
   for(int k=0;k<4;k++){
    triangle(pointsB[k],pointsB[(k+1)%4],top,rng.FRandRange(.70f,1.06f));
    triangle(pointsB[k],pointsB[(k+1)%4],foot,.42f);
   }
  }
 }
 tile.Box=FBox(face.Pt);
 if(!tile.View)tile.View=NewMesh(Rubble,nullptr,true);
 UploadSurface(tile.View,face,V::ZeroVector,3);
 if(!tile.Solid){
  auto* shape=NewObject<Mesh>(Stage);
  shape->SetMobility(EComponentMobility::Static);
  shape->SetCanEverAffectNavigation(false);shape->SetGenerateOverlapEvents(false);
  shape->SetCastShadow(false);shape->SetVisibility(false);
  shape->SetCollisionObjectType(ECC_WorldStatic);
  shape->SetCollisionResponseToAllChannels(ECR_Block);
  shape->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
  shape->SetPhysMaterialOverride(Gravel);
  shape->bUseComplexAsSimpleCollision=true;shape->bUseAsyncCooking=false;
  shape->RegisterComponent();tile.Solid=shape;BasinContacts.Add(shape);
 }
 // A static mesh collider is cooked only in the touched patches. Rigid
 // bodies still have simple/convex shapes and interact using Chaos.
 tile.Solid->CreateMeshSection_LinearColor(0,points,indices,{},{},{},{},true,false);
}
void FTableau::ResetLand(){
 for(auto& it:BasinTiles){
  if(it.Value.Solid)it.Value.Solid->DestroyComponent();
  if(it.Value.View)it.Value.View->DestroyComponent();
 }
 for(auto& row:FlatRows)for(auto* shape:row.Value)shape->DestroyComponent();
 if(Ground&&!BasinTiles.IsEmpty())Ground->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
 FlatRows.Empty();Topography.Empty();BasinTiles.Empty();BasinContacts.Empty();GravelQueue.Reset();
 BasinHits=BasinSplashes=BasinBodies=0;BasinElapsed=0.;
}
void FTableau::CutBasin(const FTarget& hit){
 using namespace SLTerrain;
 double begin=FPlatformTime::Seconds();
 const bool initial=BasinTiles.IsEmpty();
 const auto& board=Houses[12].Bounds;
 const double r=hit.Radius;
 const auto lo=Node(hit.Pos-V(r*1.15)),hi=Node(hit.Pos+V(r*1.15));
 // Remember supported rubble before replacing the contact surface.
 TArray<TPair<int,double>> affected;
 for(auto& entry:Stock){
  V center=entry.Value.WorldBox.GetCenter();
  if(V::DistSquaredXY(center,hit.Pos)<r*r*1.39)affected.Emplace(entry.Key,FloorAt(center));
 }
 TSet<FIntPoint> changed;
 for(int x=lo.X;x<=hi.X;++x)for(int y=lo.Y;y<=hi.Y;++y){
  FIntPoint node(x,y);V p(x*Step,y*Step,0.);
  double d=V::Dist2D(p,hit.Pos)/r;if(d>1.15)continue;
  double edge=FMath::Min(FMath::Min(p.X-board.Min.X,board.Max.X-p.X),FMath::Min(p.Y-board.Min.Y,board.Max.Y-p.Y));
  if(edge<-Step)continue;
  const double border=smooth((edge+Step)/(3.*Step));
  const float noise=FMath::PerlinNoise2D(FVector2D(p.X/414.,p.Y/414.));
  const float grain=FMath::PerlinNoise2D(FVector2D(p.X*.00567,p.Y*.00567));
  const double scallop=FMath::Atan2(p.Y-hit.Pos.Y,p.X-hit.Pos.X);
  d*=1.+.038*noise+.024*cos(scallop*7.)+.015*sin(scallop*13.+.3);
  if(d>=1.12)continue;
  const double inner=1.-smooth((d-.13)/.69);
  const double lip=smooth((d-.54)/.27)*smooth((1.056-d)/.24);
  const double ledge=smooth((d-.21)/.29)*smooth((.78-d)/.33);
  const double terrace=cos(d*34.+noise*2.8+grain*1.5+scallop*2.);
  const double crack=FMath::Pow(.5+.5*cos(scallop*41.+grain*3.26+d*2.),5.);
  const double mix=smooth((1.11-d)/.17);
  auto& q=Topography.FindOrAdd(node);
  q.Shale=float(sat(.18*inner+.82*lip+.44*ledge+.29*grain));
  double z=(14.-(284.+73.*hit.Grade)*inner+(94.+hit.Grade*32.)*lip+
   (noise*85.+grain*49.)*(.26+.74*lip)*mix+
   (terrace*16.+grain*32.-crack*39.)*ledge);
  z=FMath::Lerp(14.,z,border);
  if(q.Blend>0.&&q.Z<11.)z=FMath::Min(double(q.Z),z+.20*(q.Z-14.)*inner);
  else if(q.Blend>0.&&d>.72)z=FMath::Max(z,double(q.Z));
  q.Z=float(FMath::Clamp(z,-504.,218.));
  q.Blend=FMath::Max(q.Blend,float(mix));
  q.Shade=float(sat(.31+.36*lip-.182*inner+noise*.31+grain*.32+.087*cos(scallop*29.+noise)
   +ledge*(terrace*.148-crack*.122)));
  // One ring of normal samples on either side of a seam must be rebuilt.
  FIntPoint key=Patch(node);changed.Add(key);
  const int sx=x-key.X*Grid,sy=y-key.Y*Grid;
  if(sx<=1||sx==Grid-1||sy<=1||sy==Grid-1)
   for(int u:{-1,1})for(int v:{-1,1})changed.Add(Patch(node+FIntPoint(u,v)));
 }
 if(changed.IsEmpty())return;
 TSet<int> rows;
 for(auto key:changed)if(!BasinTiles.Contains(key)){BasinTiles.Add(key);rows.Add(key.X);}
 if(initial){
  Ground->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  for(int i=-Extent;i<Extent;++i)rows.Add(i);
 }
 for(int x:rows)RefillRow(x);
 for(auto key:changed)RefreshLand(key);
 // Old piles follow their support, then the first nearby pieces break free.
 for(auto& pair:affected){
  auto* stone=Stock.Find(pair.Key);if(!stone)continue;
  const V center=stone->WorldBox.GetCenter();
  double dz=FloorAt(center)-pair.Value;
  if(FMath::Abs(dz)<1.)continue;
  for(auto& p:stone->Surface.Pt)p.Z+=dz;
  for(auto& p:stone->Shape)p.Z+=dz;
  stone->WorldBox.Min.Z+=dz;stone->WorldBox.Max.Z+=dz;
  Piles[stone->Batch].Dirty=true;
 }
 FlushPiles();
 ++BasinHits;
 FRandomStream rng(43217u+BasinHits*7507u);
 int amount=13+hit.Grade*7+Detail*4;
 for(int i=0;i<amount&&GravelQueue.Num()<93;i++){
  double angle=i*2.39996+rng.FRandRange(-.28f,.28f);
  V side(cos(angle),sin(angle),0.);
  V position=hit.Pos+side*r*rng.FRandRange(.46f,.87f);
  if(position.X<board.Min.X||position.X>board.Max.X||position.Y<board.Min.Y||position.Y>board.Max.Y)continue;
  double width=rng.FRandRange(27.f,88.f)*(1.+.107*hit.Grade);
  position.Z=FloorAt(position)+width*1.23+64.;
  GravelQueue.Add({position,side,width,12,rng.RandRange(1,1000000)});
 }
 BasinElapsed=(FPlatformTime::Seconds()-begin)*1000.;
 UE_LOG(LogTemp,Display,TEXT("BASIN patches=%d floor=%.1f buildMs=%.3f"),changed.Num(),FloorAt(hit.Pos),BasinElapsed);
}
void FTableau::ScatterRim(){
 if(GravelQueue.IsEmpty())return;
 int budget=Debris.Num()>=MaxBodies?1:Detail>1?3:2;
 while(budget--&&!GravelQueue.IsEmpty()){
  auto job=GravelQueue.Pop(EAllowShrinking::No);
  FRandomStream rand(job.Seed);
  const double span=job.Width;
  TArray<V> hull;
  for(int j=0;j<6;++j){
   double angle=j*PI/3.+rand.FRandRange(-.153f,.153f);
   V side=V(cos(angle),sin(angle),0.)*span*rand.FRandRange(.71f,1.27f);
   side.Y*=.8;
   hull.Add(side+V(0,0,span*rand.FRandRange(.2f,.59f)));
   hull.Add(side*.79-V(0,0,span*rand.FRandRange(.21f,.52f)));
  }
  FSurface g;
  g.Col.Add(C(.196f,.126f,.075f)*rand.FRandRange(.58f,1.42f));
  if(!LightHull(hull,g,job.Seed))continue;
  const V drift=job.Direction*rand.FRandRange(214.f,592.f)+V(0,0,rand.FRandRange(361.f,807.f));
  int id=SpawnPiece(MoveTemp(g),FTransform(job.Origin),job.Tag,5,2,drift,rand.VRand()*224.,nullptr,0,&hull);
  if(id>0)BasinBodies++;
 }
}
