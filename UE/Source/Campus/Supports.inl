// Local game-model connections. We sample the surviving faces of each seam.
// No state in this solver counts shots.
void FTableau::Flush(){
 for(auto& batch:Batches)if(batch.Dirty)batch.Draw(Tiles);
}
void FTableau::Connect(int a,int b,FBuildingRun& home){
 auto& first=Tiles[a];auto& second=Tiles[b];
 V lo=first.Core.Min.ComponentMax(second.Core.Min),hi=first.Core.Max.ComponentMin(second.Core.Max);
 V span=(hi-lo).ComponentMax(V(0))*.5;
 int index=home.Seams.Num();
 home.Seams.Add({a,b,(lo+hi)*.5,span,31u});
 first.Neighbours.Add(index);second.Neighbours.Add(index);
}
void FTableau::Unpin(FTile& tile){
 if(tile.Fixed){
  Fixtures.Remove(tile.Fixed);tile.Fixed->DestroyComponent();tile.Fixed=nullptr;
 }
}
void FTableau::Fixture(int index){
 auto& t=Tiles[index];
 Unpin(t);
 if(!t.Live()||!t.Role)return;
 if(!t.Main()&&t.Role!=4&&t.Core.GetExtent().GetMin()<4.)return;
 auto box=t.Core;
 if(t.Strength<.999 && t.Bounds.IsValid){
  box.Min=box.Min.ComponentMax(t.Bounds.Min);box.Max=box.Max.ComponentMin(t.Bounds.Max);
  if((box.Max-box.Min).GetMin()<=0)return;
 }
 V extent=box.GetExtent();
 if(!t.Main()){
  if(t.Role==4)extent.Z=FMath::Min(13.,extent.Z);
  else if(extent.X<extent.Y)extent.X=FMath::Min(12.,extent.X);
  else extent.Y=FMath::Min(12.,extent.Y);
 }
 t.Fixed=BoxAt(box.GetCenter(),(extent-V(1.4)).ComponentMax(V(2)),true);
 t.Fixed->SetPhysMaterialOverride(Gravel);
 Fixtures.Add(t.Fixed,index);
}
void FTableau::Preload(const FTarget& hit){
 if(Series)return;
 Staging=true;
 const double near=hit.Radius*1.49;
 const int old=MountQueue.Num();
 for(int g=1;g<=44;g++){
  if(Houses[g].Active||!Structure(g))continue;
  if(Houses[g].Bounds.ComputeSquaredDistanceToPoint(hit.Pos)<near*near)Attach(g);
 }
 Staging=false;
 if(MountQueue.Num()!=old)MountQueue.Sort([&](int a,int b){
   return V::DistSquared(Tiles[a].Core.GetCenter(),hit.Pos)>V::DistSquared(Tiles[b].Core.GetCenter(),hit.Pos);
 });
}
void FTableau::MountStep(){
 if(MountQueue.IsEmpty())return;
 double begin=FPlatformTime::Seconds();
 for(int j=0;!MountQueue.IsEmpty()&&j<155;j++){
  int id=MountQueue.Pop(EAllowShrinking::No);auto& t=Tiles[id];
  if(t.Live()&&!t.Fixed)Fixture(id);
  if((j&7)==7&&(FPlatformTime::Seconds()-begin)>.00165)break;
 }
}
void FTableau::Attach(int group){
 if(!Structure(group))return;
 auto& home=Houses[group];if(home.Active)return;
 home.Active=true;
 const auto& ids=home.Indices;
 for(int j=0;j<ids.Num();j++){
  int id=ids[j];auto& t=Tiles[id];t.Neighbours.Reset();
  t.Root=t.Core.Min.Z<=52.;t.Area=VisibleArea(t.Data);
  t.Connected=false;t.Strength=1.;t.Queued=false;
  if(Staging)MountQueue.Add(id);else Fixture(id);
 }
 for(int j=0;j<ids.Num();j++){
  int id=ids[j];auto& t=Tiles[id];
  const V lo=t.Core.Min,hi=t.Core.Max;
  for(int k=0;k<j;k++){
   int peer=ids[k];const auto& o=Tiles[peer];
   bool solid=t.Main()&&o.Main();
   V delta=(hi.ComponentMin(o.Core.Max)-lo.ComponentMax(o.Core.Min));
   if(delta.GetMin()<(solid?-8.:-39.))continue;
   // Points which happen to touch diagonally do not bridge two islands.
   if(solid&&delta.GetMax()<12.)continue;
   Connect(id,peer,home);
  }
 }
 // A free-standing detail initially has an implied fixing to the nearest panel.
 for(int id:ids){
  auto& t=Tiles[id];
  if(t.Root||t.Main())continue;
  bool parent=false;
  for(int edge:t.Neighbours){
   auto& e=home.Seams[edge];
   if(Tiles[e.Left==id?e.Right:e.Left].Main()){parent=true;break;}
  }
  if(parent)continue;
  int best=-1;double d2=315.*315.;
  for(int j:ids)if(Tiles[j].Main()){
   const auto& box=Tiles[j].Core;
   V d=(box.Min.ComponentMax(t.Core.Min)-box.Max.ComponentMin(t.Core.Max)).ComponentMax(V(0));
   if(d.SizeSquared()<d2){best=j;d2=d.SizeSquared();}
  }
  if(best>=0)Connect(id,best,home);
 }
 // Raised walkways start on their two end fixings. Record the original
 // connected components only once so a newly disconnected island cannot re-pin.
 for(int id:ids){
  if(Tiles[id].Connected)continue;
  TArray<int32> open;open.Add(id);Tiles[id].Connected=true;
  bool rooted=false;FBox bounds(ForceInit);
  for(int i=0;i<open.Num();i++){
   int a=open[i];auto& t=Tiles[a];bounds+=t.Core;rooted|=t.Root;
   for(int edge:t.Neighbours){
    auto& e=home.Seams[edge];int b=e.Left==a?e.Right:e.Left;
    if(!Tiles[b].Connected){Tiles[b].Connected=true;open.Add(b);}
   }
  }
  if(!rooted){
   int axis=bounds.GetExtent().X>bounds.GetExtent().Y?0:1;
   for(int k:open){
    auto& t=Tiles[k];
    if(t.Core.Min[axis]<=bounds.Min[axis]+12.||t.Core.Max[axis]>=bounds.Max[axis]-12.)t.Root=true;
   }
  }
 }
 Supports(group,FTarget(),true);
 if(Verify||Series)UE_LOG(LogTemp,Display,TEXT("ASSEMBLY tag=%d panels=%d joints=%d"),group,ids.Num(),home.Seams.Num());
}
void FTableau::CutSeams(int group,const TArray<FCutHalf>& planes,const FBox& box){
 auto& home=Houses[group];
 for(auto& e:home.Seams){
  if(!e.Mask||!box.Intersect(FBox(e.Mid-e.Span,e.Mid+e.Span)))continue;
  if(!Tiles[e.Left].Data.Ind.Num()||!Tiles[e.Right].Data.Ind.Num())continue;
  for(int k=0;k<5;k++){
   if(!(e.Mask&(1u<<k)))continue;
   V p=e.Mid;
   if(k)p+=e.Span*V(k==1||k==2?-.76:.76,k==1||k==3?-.76:.76,k==2||k==3?-.76:.76);
   bool clipped=true;
   for(auto& f:planes)if(f.Axis.Dot(p)>f.Limit){clipped=false;break;}
   if(clipped)e.Mask&=~(1u<<k);
  }
  if(!e.Mask)home.Severed++;
 }
}
void FTableau::Unseat(int id,const FTarget& hit,bool direct){
 auto& t=Tiles[id];if(!t.Live())return;
 t.Queued=true;
 // Schedule only the panels that have lost their connection. Adjacent panels
 // can land independently. The queue bounds the number of collision cooks per tick.
 double lag=direct?Seed.FRand()*.045:FMath::Clamp(.044+V::Dist(hit.Pos,t.Core.GetCenter())*.000093+Seed.FRand()*.134,.06,.74);
 Pending.Add({id,Time+lag,hit,direct});
 Houses[t.Tag].Lost++;
}
void FTableau::Supports(int group,const FTarget& hit,bool setup){
 auto& home=Houses[group];
 TArray<int32> open;open.Reserve(home.Indices.Num()*3);
 bool again=true;
 while(again){
  again=false;open.Reset();
  // Compare each strip to its *own* intact neighbourhood. Check seams
  // across the strip as well as the immediately adjoining floor surface.
  for(int id:home.Indices){
   auto& wall=Tiles[id];if(!wall.Live()||wall.Role!=1)continue;
   double width=0.;
   int axis=wall.Core.GetExtent().X<wall.Core.GetExtent().Y?0:1;
   for(int link:wall.Neighbours){
    auto& joint=home.Seams[link];if(!joint.Mask)continue;
    int other=joint.Left==id?joint.Right:joint.Left;
    auto& plate=Tiles[other];
    if(!plate.Live()||plate.Role!=2||plate.Core.GetCenter().Z<wall.Core.GetCenter().Z)continue;
    double w=0.;
    for(int side:plate.Neighbours){
     auto& edge=home.Seams[side];if(!edge.Mask)continue;
     auto& next=Tiles[edge.Left==other?edge.Right:edge.Left];
     if(!next.Live()||next.Role!=2)continue;
     double d=FMath::Abs(next.Core.GetCenter()[axis]-wall.Core.GetCenter()[axis]);
     if(d<=FMath::Abs(plate.Core.GetCenter()[axis]-wall.Core.GetCenter()[axis])+31.)continue;
     w=FMath::Max(w,next.Strength);
    }
    width+=plate.Strength*(.14+.86*w);
   }
   if(setup)wall.OriginalSide=width;
   wall.Side=wall.OriginalSide<.001?1.:sat(width/wall.OriginalSide);
  }
  for(int id:home.Indices){
   auto& t=Tiles[id];t.Support=0.;
   if(t.Root&&t.Live()){t.Support=t.Strength;open.Add(id);}
  }
  for(int i=0;i<open.Num();i++){
   int id=open[i];auto& t=Tiles[id];
   for(int j:t.Neighbours){
    auto& e=home.Seams[j];
    if(!e.Mask)continue;
    int peer=e.Left==id?e.Right:e.Left;auto& o=Tiles[peer];
    if(!o.Live()||o.Root||o.Support>=t.Support-.000002)continue;
    // A decorative trim is never a substitute for a missing wall panel.
    if(!t.Main()&&o.Main())continue;
    V d=o.Core.GetCenter()-t.Core.GetCenter();
    bool vertical=o.Core.Min.Z>t.Core.Max.Z-16.&&d.Z>30.;
    bool below=t.Core.Min.Z>o.Core.Max.Z-16.&&d.Z< -30.;
    double weight=vertical?.977:below?.32:.582;
    if(t.Role==1&&o.Role==1&&vertical)weight*=.395+.605*t.Side;
    if(t.Role==1&&o.Role==2)weight=.87*(.67+.33*t.Side);
    if(t.Role==2&&o.Role==1&&!vertical)weight=.41;
    if(!o.Main())weight=below?.539:.79;
    double left=0.;
    for(unsigned bits=e.Mask;bits;bits&=(bits-1))left+=.2;
    double next=t.Support*weight*(.19+.81*left)*o.Strength;
    if(next>o.Support+.000002){o.Support=next;open.Add(peer);}
   }
  }
  for(int id:home.Indices){
   auto& t=Tiles[id];
   if(setup){
    if(t.Support<=.000001){t.Root=true;t.Support=1.;}
    t.Base=t.Support;continue;
   }
   if(!t.Live())continue;
   double fraction=t.Support/FMath::Max(.000001,t.Base);
   double floor=t.Role==2?.49:t.Role==1?.469:.42;
   if(t.Strength<.57||fraction<floor){
    Unseat(id,hit,t.Strength<.81);again=true;
   }
  }
 }
 Pending.Sort([](const FRelease& a,const FRelease& b){return a.Due>b.Due;});
}
