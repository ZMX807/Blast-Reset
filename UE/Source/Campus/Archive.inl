#pragma once
static bool LightHull(const TArray<V>& cloud,FSurface& solid,int seed){
 if(cloud.Num()<4)return false;
 UE::Geometry::FConvexHull3d hull;
 if(!hull.Solve(TArrayView<const V>(cloud)))return false;
 C average(.0f,.0f,.0f,0);int count=0;
 for(int i=0;i<solid.Col.Num();i+=1+solid.Col.Num()/44){average+=solid.Col[i];count++;}
 average*=1.f/FMath::Max(1,count);average.A=1.f;
 FRandomStream noise(seed*107+937);
 FSurface clean;
 V center=FBox(cloud).GetCenter();
 for(const auto& t:hull.GetTriangles()){
  V a=cloud[t.A],b=cloud[t.B],c=cloud[t.C];
  V n=(c-a).Cross(b-a).GetSafeNormal();
  if(n.IsNearlyZero())continue;
  if(n.Dot(a-center)<0.){Swap(b,c);n=-n;}
  C shade=average*noise.FRandRange(.81f,1.17f);shade.A=1.f;
  clean.Tri({a,n,shade},{b,n,shade*.94f},{c,n,shade*1.08f});
 }
 if(clean.Ind.Num()<12)return false;
 solid=MoveTemp(clean);return true;
}
void FTableau::RebuildPile(int key){
 auto& bin=Piles[key];bin.Dirty=false;
 if(bin.Keys.Num()==0){
  if(bin.Combined){PileMesh.Remove(bin.Combined);bin.Combined->DestroyComponent();}
  Piles.Remove(key);return;
 }
 bin.WorldBox=FBox(ForceInit);
 int verts=0,tris=0;
 for(int id:bin.Keys){
  const auto& stone=Stock[id];
  bin.WorldBox+=stone.WorldBox;verts+=stone.Surface.Pt.Num();tris+=stone.Surface.Ind.Num();
 }
 V pivot=bin.WorldBox.GetCenter();
 auto* mesh=bin.Combined;
 if(!mesh){
  mesh=NewMesh(Rubble,nullptr,true);bin.Combined=mesh;PileMesh.Add(mesh,key);
  mesh->bUseComplexAsSimpleCollision=false;mesh->bUseAsyncCooking=false;
  mesh->SetPhysMaterialOverride(Gravel);mesh->SetCollisionObjectType(ECC_WorldStatic);
  mesh->SetCollisionResponseToAllChannels(ECR_Block);
 }
 mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 mesh->SetWorldLocation(pivot);
 auto* view=Cast<UCampusView>(mesh);
 FSurface g;
 if(view)view->BeginSurface(verts,tris);
 else{g.Pt.Reserve(verts);g.Norm.Reserve(verts);g.Col.Reserve(verts);g.Ind.Reserve(tris);}
 TArray<TArray<V>> shapes;shapes.Reserve(bin.Keys.Num());
 for(int id:bin.Keys){
  const auto& stone=Stock[id];const auto& data=stone.Surface;
  if(view)AppendDisplay(view,data,pivot,3,pivot);
  else{
   int base=g.Pt.Num();
   for(auto& p:data.Pt)g.Pt.Add(p-pivot);
   g.Norm.Append(data.Norm);g.Col.Append(data.Col);
   for(int ix:data.Ind)g.Ind.Add(base+ix);
  }
  auto& hull=shapes.AddDefaulted_GetRef();hull.Reserve(stone.Shape.Num());
  for(auto& p:stone.Shape)hull.Add(p-pivot);
 }
 if(view)view->EndSurface();else UploadSurface(mesh,g,pivot,3);

 mesh->SetCollisionConvexMeshes(shapes);
 mesh->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
}
void FTableau::FlushPiles(){
 TArray<int,TInlineAllocator<12>> todo;
 for(auto& it:Piles)if(it.Value.Dirty)todo.Add(it.Key);
 for(int key:todo)RebuildPile(key);
}
void FTableau::Archive(){
 if(Time<NextPack||Debris.IsEmpty())return;
 NextPack=Time+.027;
 TArray<int,TInlineAllocator<512>> ready;
 for(auto& it:Debris){
  auto& item=it.Value;
  if(Time-item.Born<1.05)continue;
  if(!item.Resting&&item.Body->RigidBodyIsAwake())continue;
  bool inFlight=false;
  for(auto& fx:Bursts)if(!fx.Cut&&fx.Start>0&&fx.Spot.BodyID==it.Key){inFlight=true;break;}
  if(!inFlight)ready.Add(it.Key);
 }
 if(ready.IsEmpty()){NextPack=Time+.124;return;}
 // Pick the largest spatially coherent batch to avoid rebuilding a
 // compound hull just for one piece when an entire stack is already asleep.
 int chosen=ready[0];
 if(!Series&&ready.Num()>10){
  TMap<FIntVector,int> counts;counts.Reserve(ready.Num()/3+5);int best=0;
  for(int id:ready){
   V p=Debris[id].Body->GetComponentLocation();
   FIntVector cell(FMath::FloorToInt(p.X/805.),FMath::FloorToInt(p.Y/805.),FMath::FloorToInt(p.Z/700.));
   int n=++counts.FindOrAdd(cell);
   if(n>best){best=n;chosen=id;if(best>=14)break;}
  }
 }
 V anchor=Debris[chosen].Body->GetComponentLocation();
 int batch=-1;
 for(auto& i:Piles){
  if(i.Value.Keys.Num()<=9&&i.Value.WorldBox.IsValid&&V::DistSquared(anchor,i.Value.WorldBox.GetCenter())<860.*860.){batch=i.Key;break;}
 }
 if(batch<0){batch=++NextPile;Piles.Add(batch);}
 auto& group=Piles[batch];group.Dirty=true;
 int added=0;
 for(int id:ready){
  auto& item=Debris[id];auto tf=item.Body->GetComponentTransform();
  if(V::DistSquared(tf.GetLocation(),anchor)>1160.*1160.)continue;
  FRestStone& stone=Stock.Add(id);
  stone.Family=item.Tag;stone.Generation=item.Generation;stone.Role=item.Role;stone.Batch=batch;
  stone.Shape=MoveTemp(item.Shape);stone.Surface=MoveTemp(item.Geometry);
  auto& g=stone.Surface;
  // Simplify late generations of small rubble from their own convex shape.
  // The original large wall and floor features keep their cut triangles.
  int maxIndices=(Series?12500:(Quality>=4?5950:Quality>=2?3100:1300));
  bool fine=item.Role==5||(item.Generation>=2&&item.LocalBounds.GetExtent().GetMax()<94.);
  if((g.Ind.Num()>maxIndices||(!Series&&fine&&g.Ind.Num()>330)||(Stock.Num()>3900&&g.Ind.Num()>770))&&LightHull(stone.Shape,g,id))LODCount++;
  for(V& p:g.Pt)p=tf.TransformPosition(p);
  for(V& n:g.Norm)n=tf.TransformVectorNoScale(n);
  for(V& p:stone.Shape)p=tf.TransformPosition(p);
  stone.WorldBox=FBox(g.Pt);
  // The original panel can include trim outside its collision proxy. Keep
  // the visible piece and its compound shape together above the display base.
  const double surface=FloorAt(stone.WorldBox.GetCenter());
  if(stone.WorldBox.GetCenter().Z<surface-2.&&stone.WorldBox.Min.Z<surface-14.){
   double lift=surface+.5-stone.WorldBox.Min.Z;
   for(V& p:g.Pt)p.Z+=lift;
   for(V& p:stone.Shape)p.Z+=lift;
   stone.WorldBox.Min.Z+=lift;stone.WorldBox.Max.Z+=lift;
  }
  group.Keys.Add(id);ErasePiece(id);StockMade++;added++;
  if(group.Keys.Num()>=18||added>=(Pending.IsEmpty()?14:8))break;
 }
 RebuildPile(batch);
 if(!Series&&ready.Num()>38)NextPack=Time+.015;
 else if(added<3)NextPack=Time+.108;
}
int FTableau::RestoreOne(int id){
 auto* old=Stock.Find(id);if(!old)return -1;
 FRestStone piece=MoveTemp(*old);Stock.Remove(id);
 auto& group=Piles[piece.Batch];group.Dirty=true;group.Keys.RemoveSingleSwap(id,EAllowShrinking::No);
 int which=SpawnPiece(MoveTemp(piece.Surface),FTransform::Identity,piece.Family,piece.Role,piece.Generation,V::ZeroVector,V::ZeroVector,nullptr,id,&piece.Shape);
 RecoveredFromStock++;return which;
}
void FTableau::RestoreArea(const FTarget& hit){
 if(Stock.IsEmpty())return;
 double reach=hit.Radius*1.24;
 TArray<TPair<double,int>,TInlineAllocator<128>> nearby;
 for(auto& p:Piles){
  auto& group=p.Value;
  if(group.WorldBox.ComputeSquaredDistanceToPoint(hit.Pos)>reach*reach)continue;
  for(int id:group.Keys){
   if(id==hit.BodyID)continue;
   auto& stone=Stock[id];double d=stone.WorldBox.ComputeSquaredDistanceToPoint(hit.Pos);
   if(d<reach*reach)nearby.Emplace(d,id);
  }
 }
 nearby.Sort([](const auto& a,const auto& b){return a.Key<b.Key;});
 if(hit.BodyID>=0)RestoreOne(hit.BodyID);
 int quota=Debris.Num()>=MaxBodies?2:hit.Giant?(17+Detail*4):hit.Wide?(7+Detail*2):(4+Detail);
 // A manual pick always restores the exact body first. During a continuous
 // sequence only bound the nearby secondary pieces, never structural panels.
 if(hit.Automatic&&Debris.Num()>MaxBodies*.26)quota=FMath::Min(quota,3+Detail);
 for(auto& p:nearby){
  if(quota--<=0)break;
  if(Series)RestoreOne(p.Value);
  else if(RestoreRequests.Num()<40)RestoreRequests.Add({p.Value,hit});
 }
 FlushPiles();
}
void FTableau::WakePileAt(V point,int amount){
 if(Stock.IsEmpty())return;
 TArray<TPair<double,int>,TInlineAllocator<64>> near;
 for(auto& p:Piles){
  auto& group=p.Value;
  if(group.WorldBox.ComputeSquaredDistanceToPoint(point)>428.*428.)continue;
  for(int id:group.Keys){
   auto& stone=Stock[id];
   if(stone.WorldBox.Max.Z<point.Z-122.)continue;
   double d=stone.WorldBox.ComputeSquaredDistanceToPoint(point);
   if(d<307.*307.)near.Emplace(d,id);
  }
 }
 near.Sort([](const auto& a,const auto& b){return a.Key<b.Key;});
 for(auto& p:near){if(amount--<=0)break;RestoreOne(p.Value);}
}
void FTableau::WakeQueued(){
 // Process one local cache group per tick, so its compound body only cooks once.
 if(!RestoreRequests.IsEmpty()){
  int group=-1,count=0;
  for(int j=0;j<RestoreRequests.Num()&&count<4;){
   auto job=RestoreRequests[j];auto* stone=Stock.Find(job.Key);
   if(!stone){RestoreRequests.RemoveAt(j,1,EAllowShrinking::No);continue;}
   if(group!=-1&&stone->Batch!=group){j++;continue;}
   group=stone->Batch;int id=RestoreOne(job.Key);count++;
   RestoreRequests.RemoveAt(j,1,EAllowShrinking::No);
   if(auto* piece=Debris.Find(id)){
    auto& hit=job.Event;
    V delta=piece->Body->GetComponentLocation()-hit.Pos;
    double strength=sat(1.-delta.Size()/(hit.Radius*1.36));
    V v=delta.GetSafeNormal()*356.+hit.Normal*206.+V(0,0,189.)+Seed.VRand()*104.;
    piece->Body->SetPhysicsLinearVelocity(v*strength);
    piece->Body->SetPhysicsAngularVelocityInDegrees(Seed.VRand()*strength*172.);
    if(strength>.38&&Retries.Num()<16&&Debris.Num()<MaxBodies&&piece->Generation<4)
     Retries.Add({id,.72,hit});
    else if(strength>.66&&piece->Generation>=4){ErasePiece(id);Retired++;}
   }
  }
  if(group>=0)FlushPiles();
 }
 if(WakePoints.Num()&&Debris.Num()<MaxBodies&&(Series||Time>=NextWakePuff)){
  const bool dense=Infinite&&BusyCount>MaxBodies*.25;
  NextWakePuff=Time+(dense?.114:.069);
  WakePileAt(WakePoints[0],dense?1:3);FlushPiles();
 }
 WakePoints.Reset();
}
void FTableau::ResetStock(){
 ClusterCursor=Clustered=0;NextCompact=Time;
 MountQueue.Reset();Grit.Reset();RestoreRequests.Reset();
 for(auto& p:Piles)if(p.Value.Combined)p.Value.Combined->DestroyComponent();
 Stock.Empty();Piles.Empty();PileMesh.Empty();WakePoints.Reset();Retries.Reset();
 NextPile=StockMade=RecoveredFromStock=Retired=LODCount=0;NextPack=Time;
}
void FTableau::RecutStep(){
 if(Retries.Num()==0)return;
 int count=FMath::Min(!Series&&Debris.Num()>MaxBodies*.36?1:2,Retries.Num());
 for(int n=0;n<count;n++){
  auto job=Retries.Pop(EAllowShrinking::No);
  if(Debris.Num()>MaxBodies*1.15)continue;
  if(SplitPiece(job.Id,job.Hit.Pos,job.Hit.Normal,job.Force)){Refractures++;}
 }
}
