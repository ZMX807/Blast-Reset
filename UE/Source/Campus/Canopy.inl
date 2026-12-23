// The optional near/far pair shares one scene component. Picking and logical
// cuts always use the full-detail tile. A far mesh gets the same cut volume.
static void CutFoliage(const FSurface& src,FSurface& out,const TArray<FCutHalf>& planes,const FBox& mask){
 TArray<FCutFace> kept,cut;
 TArray<int> idx;idx.Init(-1,src.Pt.Num());
 out.Pt.Reserve(src.Pt.Num());out.Col.Reserve(src.Col.Num());out.Norm.Reserve(src.Pt.Num());out.Ind.Reserve(src.Ind.Num());
 auto keep=[&](int id){int& j=idx[id];if(j<0)j=out.Add(src.Vertex(id));out.Ind.Add(j);};
 for(int k=0;k<src.Ind.Num();k+=3){
  int i=src.Ind[k],j=src.Ind[k+1],l=src.Ind[k+2];
  FBox tri(ForceInit);tri+=src.Pt[i];tri+=src.Pt[j];tri+=src.Pt[l];
  if(mask.Intersect(tri)){
   kept.Reset();cut.Reset();
   SLSubtract({src.Vertex(i),src.Vertex(j),src.Vertex(l)},planes,kept,cut);
   if(cut.Num()){
    for(const auto& f:kept)out.Tri(f.A,f.B,f.C);
    continue;
   }
  }
  keep(i);keep(j);keep(l);
 }
}
void FTableau::LoadFoliage(){
 if(Series||FParse::Param(FCommandLine::Get(),TEXT("FullTrees")))return;
 TArray<uint8> data;
 if(!FFileHelper::LoadFileToArray(data,*Media(TEXT("foliage.bin")))||data.Num()<4)return;
 const uint8* next=data.GetData();
 const uint8* end=next+data.Num();
 auto integer=[&](){int32 v;FMemory::Memcpy(&v,next,4);next+=4;return v;};
 auto vector=[&](){FVector3f v;FMemory::Memcpy(&v,next,12);next+=12;return V(v);};
 int total=integer();int64 tris=0,old=0;
 for(int i=0;i<total;i++){
  if(next+68>end)break;
  integer();int id=integer();next+=24;
  int group=integer();V pos=vector();next+=12;int nv=integer(),ni=integer();
  if(nv<0||ni<0||end-next<int64(nv)*36+int64(ni)*4||ni%3||!Batches.IsValidIndex(id))break;
  auto& bin=Batches[id];
  if((group!=15&&group!=16)||bin.Tag!=group||bin.Members.Num()!=1)break;
  bin.Far=MakeUnique<FSurface>();auto& g=*bin.Far;
  g.Pt.Reserve(nv);g.Norm.Reserve(nv);g.Col.Reserve(nv);g.Ind.SetNumUninitialized(ni);
  for(int j=0;j<nv;j++){g.Pt.Add(vector()+pos);g.Norm.Add(vector());V c=vector();g.Col.Emplace(c.X,c.Y,c.Z,1);}
  FMemory::Memcpy(g.Ind.GetData(),next,ni*4);next+=ni*4;
  if(g.Ind.ContainsByPredicate([&](int ix){return ix<0||ix>=nv;})){bin.Far.Reset();break;}
  auto& nearTile=Tiles[bin.Members[0]];
  bin.Distant=true;Canopies.Add(id);tris+=ni/3;old+=nearTile.Data.Ind.Num()/3;
 }
 UE_LOG(LogTemp,Display,TEXT("CANOPIES nodes=%d near=%lld far=%lld"),Canopies.Num(),(long long)old,(long long)tris);
}
void FTableau::UpdateFoliage(){
 if(Canopies.IsEmpty()||Time<NextCanopy)return;
 NextCanopy=Time+.055;
 double scale=FMath::Clamp(FMath::Sqrt(double(Width)/1920.),.78,1.28);
 double nearRange=(9800.+FMath::Min(Quality,5)*3050.)*scale;
 double began=FPlatformTime::Seconds();
 int edits=0;
 for(int id:Canopies){
  auto& bin=Batches[id];const auto& bounds=Tiles[bin.Members[0]].Bounds;
  if(!bounds.IsValid)continue;
  const double radius=nearRange*(bin.Distant?1.:1.22);
  bool distant=bounds.ComputeSquaredDistanceToPoint(Eye)>radius*radius;
  if(bin.Distant==distant)continue;
  bin.Distant=distant;bin.Dirty=true;bin.Draw(Tiles);edits++;
  NextCanopy=Time;
  if(edits>=4||FPlatformTime::Seconds()-began>.00112)return;
 }
}
