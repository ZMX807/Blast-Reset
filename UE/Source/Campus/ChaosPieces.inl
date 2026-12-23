// The transforms given to this function map the supplied vertices to world space.
// Persist both the exact triangle soup (for picking and cutting) and a Chaos shape.
int FTableau::SpawnPiece(FSurface&& geo,const FTransform& space,int tag,int role,int gen,V velocity,V spin,const FBox* full,int reuse,const TArray<V>* known){
 if(geo.Ind.Num()<3||geo.Pt.Num()<3)return -1;
 const FBox bounds(geo.Pt);
 if(bounds.GetExtent().GetMax()<2.5)return -1;
 V pivot=full?full->GetCenter():bounds.GetCenter();
 V pos=space.TransformPosition(pivot);
 const FQuat rot=space.GetRotation();
 for(auto& q:geo.Pt)q-=pivot;
 const FBox local(geo.Pt);
 V extent=full?full->GetExtent():local.GetExtent();
 UPrimitiveComponent* body=nullptr;Mesh* model=nullptr;
 TArray<V> hull;
 const bool cached=known&&known->Num()>=4;
 if(cached){hull.Reserve(known->Num());for(const V& p:*known)hull.Add(p-pivot);}
 const bool convex=cached||(!full&&SLHull7(geo.Pt,hull)&&hull.Num()>=4);
 V shapeExtent=(extent*.947-V(.6)).ComponentMax(V(2.8));
 if(convex){
  if(gen>0&&geo.Ind.Num()>(Quality<=2?3900:Series?16800:7700)&&LightHull(hull,geo,NextChunk))LODCount++;
  if(!cached)for(auto& v:hull)v*=.953;
 }
 else{
  hull.Reset();
  for(int x:{-1,1})for(int y:{-1,1})for(int z:{-1,1})hull.Add(shapeExtent*V(x,y,z));
 }
 double lowest=0.,reach=0.;
 for(auto& v:hull){lowest=FMath::Min(lowest,rot.RotateVector(v).Z);reach=FMath::Max(reach,v.Size());}
 pos.Z=FMath::Max(pos.Z,FloorAt(pos)+.85-lowest);
 if(convex){
  model=NewMesh(Rubble,nullptr,true);
  model->SetWorldLocationAndRotation(pos,rot);
  model->bUseComplexAsSimpleCollision=false;model->bUseAsyncCooking=false;
  UploadSurface(model,geo,pivot,3);
  model->AddCollisionConvexMesh(hull);
  body=model;ConvexMade++;
 }else{
  auto shape=BoxAt(pos,shapeExtent);
  shape->SetWorldRotation(rot);body=shape;
  model=NewMesh(Rubble,shape,true);UploadSurface(model,geo,pivot,3);
 }
 body->SetPhysMaterialOverride(Gravel);
 body->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
 body->SetCollisionObjectType(ECC_PhysicsBody);
 body->SetCollisionResponseToAllChannels(ECR_Block);
 body->SetGenerateOverlapEvents(false);body->SetNotifyRigidBodyCollision(true);
 body->OnComponentHit.AddDynamic(Owner,&ADiorama::OnImpact);
 body->SetSimulatePhysics(true);
 const bool fast=velocity.SizeSquared()>190.*190.;
 const bool slender=extent.GetMin()<18.&&extent.GetMax()>62.;
 const bool sweep=Series?((extent.GetMin()<20.||gen>0)&&extent.GetMax()>48.):(slender&&fast);
 body->SetUseCCD(sweep&&Debris.Num()<MaxBodies);
 if(!Series&&(role==5||extent.GetMax()<42.))model->SetCastShadow(false);
 double mass=FMath::Clamp(extent.X*extent.Y*extent.Z*.000183,14.,317.);
 body->SetMassOverrideInKg(NAME_None,float(mass),true);
 body->SetMaxDepenetrationVelocity(NAME_None,363.f);
 body->SetLinearDamping(.201f);body->SetAngularDamping(.955f);
 body->SetPhysicsLinearVelocity(velocity.GetClampedToMaxSize(1130.));
 body->SetPhysicsAngularVelocityInDegrees(spin.GetClampedToMaxSize(254.));
 int id=reuse>0?reuse:NextChunk++;
 FChunk& item=Debris.Add(id);
 item.Tag=tag;item.Role=role;item.Generation=gen;
 item.LocalBounds=local;item.Geometry=MoveTemp(geo);item.Body=body;item.Visual=model;
 item.Started=pos;item.HullN=hull.Num();item.Shape=MoveTemp(hull);item.CheckHeight=reach+20.;
 item.CanSweep=slender&&!Series;item.Sweeping=sweep&&Debris.Num()<MaxBodies;
 item.Born=Time;item.NextSound=Time+.074;item.NextBreak=Time+.34;
 Bodies.Add(body,id);
 DynamicMade+=int(body->IsSimulatingPhysics());
 return id;
}
void FTableau::Wake(FChunk& piece){
 auto* body=piece.Body;
 if(piece.Resting){
  piece.Resting=false;
  RestCount--;Woken++;
  body->SetSimulatePhysics(true);
 }
 if(piece.Muted){body->SetNotifyRigidBodyCollision(true);piece.Muted=false;}
 if(piece.CanSweep&&!piece.Sweeping){body->SetUseCCD(true);piece.Sweeping=true;}
 if(piece.Damp){
  piece.Damp=false;body->SetLinearDamping(.201f);body->SetAngularDamping(.955f);
 }
 piece.Measure=-1.;piece.Still=0.;piece.Quiet=0.;
 body->WakeAllRigidBodies();
}
void FTableau::WakeAbove(V location,double radius){
 if(RestCount<1)return;
 double reach=radius+217.;
 for(auto& entry:Debris){
  auto& piece=entry.Value;if(!piece.Resting)continue;
  auto pos=piece.Body->GetComponentLocation();
  if(pos.Z<location.Z-reach)continue;
  if(V::DistSquared2D(pos,location)<=reach*reach)Wake(piece);
 }
}
void FTableau::ErasePiece(int id){
 auto* item=Debris.Find(id);if(!item)return;
 if(item->Resting)RestCount--;
 Bodies.Remove(item->Body);
 item->Body->OnComponentHit.RemoveDynamic(Owner,&ADiorama::OnImpact);
 if(item->Visual!=item->Body)item->Visual->DestroyComponent();
 item->Body->DestroyComponent();Debris.Remove(id);
}
void FTableau::Release(const FRelease& job){
 auto& panel=Tiles[job.Index];
 if(!panel.Queued)return;
 panel.Queued=false;WalkDirty=true;
 if(!panel.Data.Ind.Num())return;
 const auto& hit=job.From;
 WakeAbove(panel.Core.GetCenter(),panel.Core.GetExtent().GetMax());
 Unpin(panel);
 if(!panel.Saved)panel.Saved=MakeUnique<FSurface>(panel.Data);
 auto geo=MoveTemp(panel.Data);panel.Data=FSurface();panel.Commit();
 Batches[panel.Batch].Dirty=true;
 V loc=panel.Core.GetCenter(),offset=loc-hit.Pos;
 V out=offset.GetSafeNormal();
 bool close=offset.Size()<hit.Radius*1.27;
 const bool blasted=job.Direct&&close;
 double gain=sat(1.-offset.Size()/(hit.Radius*1.65));
 V velocity=Seed.VRand()*37.+V(0,0,-24.);
 if(blasted)velocity+=(out*.93+hit.Normal*.63+V(0,0,.38)+Seed.VRand()*.3)*(164.+gain*489.);
 else velocity+=(out+hit.Normal*.36)*gain*271.;
 if(panel.Role==1){
  bool alongX=panel.Core.GetExtent().X<panel.Core.GetExtent().Y;
  V away=loc-Houses[panel.Tag].Bounds.GetCenter();
  V side=alongX?V(FMath::Sign(away.X),0,0):V(0,FMath::Sign(away.Y),0);
  velocity+=side*Seed.FRandRange(32.f,109.f);
 }
 if(hit.Giant&&close){
  V outward=offset.GetSafeNormal2D();
  velocity+=outward*(141.+248.*gain)+V::UpVector*(218.+257.*gain);
 }
 V spin=Seed.VRand()*(hit.Giant&&close?172.:blasted?104.:43.);
 const bool intact=panel.Main()&&(panel.Strength>.992||geo.Ind.Num()==panel.Saved->Ind.Num());
 DustColour(geo,hit,blasted?1.:.52,job.Index*83+37);
 if(!intact)ShellTinyPlate(geo);
 // The uncut core of a wall/slab gets its exact thin box; torn and irregular
 // shapes use separately cooked convex hulls, with no collision on the old mesh.
 int id=SpawnPiece(MoveTemp(geo),FTransform::Identity,panel.Tag,panel.Role,0,velocity,spin,intact?&panel.Core:nullptr);
 if(id>0&&blasted&&panel.Core.GetExtent().GetMax()>115.&&Debris.Num()<MaxBodies*.66&&(Series||Seed.FRand()<(.48+.104*Detail))){
  if(SplitPiece(id,hit.Pos,hit.Normal,.69+gain*.37))DirectSplits++;
 }
}
bool FTableau::SplitPiece(int id,V hit,V push,double gain,bool mechanical){
 auto* src=Debris.Find(id);if(!src)return false;
 auto* body=src->Body;
 const FTransform xf=body->GetComponentTransform();
 FBox local=src->LocalBounds;
 V e=local.GetExtent(),mid=local.GetCenter();
 if(src->Generation>=(mechanical?2:6)||e.GetMax()<(mechanical?158.:16.))return false;
 V near=local.GetClosestPointTo(xf.InverseTransformPosition(hit));
 int dim=e.X>e.Y?0:1;if(e.Z>e[dim])dim=2;
 V axis=V::ZeroVector;axis[dim]=1.;
 V point=FMath::Lerp(mid,near,mechanical?.29:.43);
 FSurface l,r;bool ok=false;
 V dir=axis;
 for(int pass=0;pass<2&&!ok;pass++){
  dir=(axis+Seed.VRand()*(pass?.27:.71)).GetSafeNormal();
  if(pass)point=mid;
  ok=SLSplit7(src->Geometry,point,dir,l,r,Seed.RandRange(1,2000000))&&l.Ind.Num()>=3&&r.Ind.Num()>=3;
  if(ok)ok=FBox(l.Pt).GetExtent().GetMax()>4.&&FBox(r.Pt).GetExtent().GetMax()>4.;
 }
 if(!ok)return false;
 if((src->Generation<2&&(Detail>=2||Series))||src->Generation==0){
  BrokenEdge(l,point,dir,id);BrokenEdge(r,point,dir,id);
 }
 if(src->Generation<2&&Detail>=2){
  GritOnCut(l,point,dir,id*17+47);
  GritOnCut(r,point,-dir,id*47+83);
 }
 const int tag=src->Tag,role=src->Role,gen=src->Generation+1;
 V spin=body->GetPhysicsAngularVelocityInDegrees();
 V vel=body->GetPhysicsLinearVelocity()*(mechanical?.43:.86);
 V direction=xf.TransformVectorNoScale(dir);
 ErasePiece(id);
 for(int side=-1;side<=1;side+=2){
  FSurface& g=side<0?l:r;
  V c=xf.TransformPosition(FBox(g.Pt).GetCenter());
  V radius=(c-hit).GetSafeNormal();
  V motion=vel+push*(gain*203.)+(direction*side*166.+radius*180.+V(0,0,96.)+Seed.VRand()*51.)*gain;
  V rot=spin+Seed.VRand()*gain*133.;
  SpawnPiece(MoveTemp(g),xf,tag,role,gen,motion,rot);
 }
 CutTotal++;return true;
}
void FTableau::Ripple(const FTarget& hit){
 RestoreArea(hit);
 double range=hit.Radius*(hit.Giant?1.58:1.36);
 WakeAbove(hit.Pos,range);
 TArray<TPair<double,int>> picked;
 for(auto& it:Debris){
  auto& c=it.Value;
  auto xf=c.Body->GetComponentTransform();
  V local=xf.InverseTransformPosition(hit.Pos);
  double d=V::Dist(local,c.LocalBounds.GetClosestPointTo(local));
  bool target=it.Key==hit.BodyID;
  if(d>range&&!target)continue;
  if(target||d<hit.Radius*.91)picked.Emplace(target?-1.:d,it.Key);
  double gain=sat(1.-d/range);
  if(gain>.04){
   Wake(c);
   V away=(xf.GetLocation()-hit.Pos).GetSafeNormal();
   V v=away*356.+hit.Normal*206.+V(0,0,189.)+Seed.VRand()*104.;
   if(hit.Giant)v=v*1.48+V::UpVector*247.;
   c.Body->SetPhysicsLinearVelocity((c.Body->GetPhysicsLinearVelocity()+v*gain).GetClampedToMaxSize(1100.));
   c.Body->SetPhysicsAngularVelocityInDegrees(Seed.VRand()*gain*172.);
  }
 }
 picked.Sort([](const TPair<double,int>& a,const TPair<double,int>& b){return a.Key<b.Key;});
 int quota=hit.Wide?(4+Detail*2):(2+Detail);
 if(hit.Automatic&&Debris.Num()>MaxBodies*.31)quota=2+Detail;
 for(auto& pair:picked){
  if(!quota)break;
  auto* item=Debris.Find(pair.Value);if(!item)continue;
  if(pair.Key>=0&&item->Generation<4&&Retries.Num()<21&&Debris.Num()<MaxBodies){
   Retries.Add({pair.Value,.76,hit});quota--;continue;
  }
  if(pair.Key>=0&&Debris.Num()>=MaxBodies&&item->Generation<4)continue;
  if(pair.Key>=0&&item->Generation>=4&&pair.Key<hit.Radius*.53){
   ErasePiece(pair.Value);Retired++;quota--;continue;
  }
  if(SplitPiece(pair.Value,hit.Pos,hit.Normal,.8)){
   quota--;Refractures++;
   if(pair.Key<0)UE_LOG(LogTemp,Display,TEXT("REBREAK body=%d frame=%d"),pair.Value,Frame);
  }else if(pair.Key<0 || (pair.Key<hit.Radius*.48&&item->Generation>=4)){
   // The last crumb disintegrates into short-lived grains. Large pieces stay.
   if(item->LocalBounds.GetExtent().GetMax()<25.||item->Generation>=6){
    ErasePiece(pair.Value);ContactDust(hit.Pos,.53);quota--;Refractures++;
   }
  }
 }
}
