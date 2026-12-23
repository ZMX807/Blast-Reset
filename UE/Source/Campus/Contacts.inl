void ADiorama::OnImpact(UPrimitiveComponent* component,AActor* otherActor,UPrimitiveComponent* other,FVector impulse,const FHitResult& result){
 if(Set&&Set->Ready)Set->OnContact(component,other,impulse,result.ImpactPoint,result.ImpactNormal);
}
void FTableau::OnContact(UPrimitiveComponent* self,UPrimitiveComponent* other,V impulse,V point,V normal){
 // Physics callbacks enqueue immutable values. No rigid bodies are destroyed
 // or re-cooked while Chaos is dispatching contacts.
 if(Timed)ContactCount++;
 int* who=Bodies.Find(self);if(!who||!other)return;
 auto* item=Debris.Find(*who);if(!item)return;
 const int* peer=Bodies.Find(other);const int* fixed=Fixtures.Find(other);
 bool frozen=PileMesh.Contains(other);
 const bool floor=IsGround(other);
 if(!peer&&!fixed&&!frozen&&!floor)return;
 item->LastTouch=Time;
 V relative=item->Sample;
 if(peer)if(auto* otherObj=Debris.Find(*peer))relative-=otherObj->Sample;
 double speed=FMath::Abs(relative.Dot(normal));
 // A resting stack can transfer large reaction forces without an impact.
 if(speed<41.||relative.SizeSquared()<45.*45.)return;
 if(frozen&&speed>501.&&WakePoints.Num()<2)WakePoints.Add(point);
 if(speed<43.)return;
 if(floor){FloorHits++;if(point.Z< -32.)BasinSplashes++;}
 if(peer){StackHits++;item->Supported=true;}
 if(item->NextSound>Time||Contacts.Num()>95||speed<99.)return;
 Contacts.Add({*who,peer?*peer:-1,fixed?*fixed:-1,point,speed});
 item->NextSound=Time+.16;
}
void FTableau::TrimAudio(bool all){
 for(int j=Sounds.Num()-1;j>=0;j--){
  auto& c=Sounds[j];
  if(!all&&c.Until>Time&&c.Player.IsValid())continue;
  if(auto player=c.Player.Get()){player->Stop();player->DestroyComponent();}
  Sounds.RemoveAtSwap(j,1,EAllowShrinking::No);
 }
}
void FTableau::Sound(const TArray<uint8>& audio,double gain,double pitch){
 if(audio.Num()<=44||Demo||Sounds.Num()>=10)return;
 auto wave=NewObject<USoundWaveProcedural>(Stage);
 wave->SetSampleRate(48000);wave->NumChannels=1;
 wave->Duration=(audio.Num()-44)/96000.f;wave->bLooping=false;wave->SoundGroup=SOUNDGROUP_Effects;
 wave->QueueAudio(audio.GetData()+44,audio.Num()-44);
 if(auto player=UGameplayStatics::SpawnSound2D(World,wave,float(gain*Volume),float(pitch),0,nullptr,false,false))Sounds.Add({player,Time+wave->Duration/FMath::Max(pitch,.5)+.1});
}
void FTableau::ContactDust(V pos,double force){
 if(DustCloud.Num()==0)return;
 if(GpuMist){BurstMist(pos,force);return;}
 for(int k=0;k<(force>.79?5:3);k++){
  auto& cloud=DustCloud[CloudCursor++%DustCloud.Num()];
  V d=Seed.VRand();d.Z=.37+Seed.FRand()*.77;
  cloud.Pos=pos+d*31.;cloud.Pos.Z=FMath::Max(47.,cloud.Pos.Z);
  cloud.Start=Time;cloud.Spin=Seed.FRand()*360.;cloud.Drift=d*(68.+92.*force);
  cloud.Scale=(112.+Seed.FRand()*163.)*(.5+force);cloud.Duration=.68+Seed.FRand()*.85;
 }
}
void FTableau::Sim(){
 const double start=FPlatformTime::Seconds();
 double mark=start;
 MountStep();ScatterRim();Gather(0,mark);
 // Distribute expensive synchronous Chaos cooks over different frames.
 // Deadlines keep background work progressing even during a long burst.
 auto spent=[&](){return (FPlatformTime::Seconds()-start)*1000.+LastCarve;};
 if(Series||spent()<1.52||Time>=QueueBy){
  QueueBy=Time+.096;WakeQueued();
  if(Series||spent()<1.87||Time>=CutBy||Retries.Num()>15){CutBy=Time+.081;RecutStep();}
 }
 if(Series||spent()<2.04||Time>=GritBy){GritBy=Time+.092;ProcessGrit();}
 Gather(1,mark);
 if(Contacts.Num()){
  Contacts.Sort([](const FContactEvent& a,const FContactEvent& b){return a.Speed>b.Speed;});
  int breakBudget=Debris.Num()<MaxBodies?(Detail>=3&&(Series||spent()<1.4)?2:1):0;TSet<int> changed;
  if(Infinite&&BusyCount>MaxBodies*.31)breakBudget=FMath::Min(1,breakBudget);
  for(auto& c:Contacts){
   auto* item=Debris.Find(c.Id);if(!item)continue;
   if(c.Speed>236.&&c.Peer>=0){
    if(auto* mate=Debris.Find(c.Peer);mate&&mate->Resting)Wake(*mate);
    if(item->Resting)Wake(*item);
    if(c.Speed>475.)WakeAbove(c.At,116.);
   }
   double force=sat((c.Speed-45.)/645.);
   if(Time>=NextAudio&&c.Speed>156.){
    int sample=(item->Role==2&&force>.41)?4:force>.23?2:0;
    sample+=Seed.RandRange(0,1);
    Sound(Clink[sample],.086+.263*force,Seed.FRandRange(.86f,1.16f));
    if(Series||DualFilm)UE_LOG(LogTemp,Display,TEXT("CLACK frame=%d sample=%d weight=%.3f"),Frame-48,sample,force);
    NextAudio=Time+.088;ImpactSounds++;
   }
   if(Time>=NextDust&&force>.24){
    ContactDust(c.At,force);NextDust=Time+.027;
   }
   if(breakBudget>0&&c.Panel>=0&&c.Speed>557.&&item->Role<=2){
    auto& t=Tiles[c.Panel];
    if(t.Live()&&t.Strength<.97){
     t.Strength*=1.-.38*force;
     changed.Add(t.Tag);
    }
   }
   if(breakBudget>0 && Time>=item->NextBreak && c.Speed>(item->Generation==0?690.:1035.) && item->Generation<=1 && item->Sample.Size()>675.){
    if(SplitPiece(c.Id,c.At,V::UpVector,.24,true)){Secondary++;breakBudget--;}
   }
  }
  for(int g:changed){FTarget at;at.Pos=Contacts[0].At;at.Tag=g;at.Radius=96.;Supports(g,at);}
  Contacts.Reset();
 }
 Gather(2,mark);
 int released=0;
 int releaseQuota=Debris.Num()<MaxBodies?7+Detail:(Debris.Num()<MaxBodies*1.3?4:2);
 if(Series)releaseQuota=12;
 while(!Pending.IsEmpty()&&released<releaseQuota&&Pending.Last().Due<=Time){
  if(!Series&&released>=(Pending.Num()>75?2:1)&&spent()>(Pending.Num()>75?4.15:2.85))break;
  FRelease job=Pending.Pop(EAllowShrinking::No);Release(job);released++;
 }
 if((released>=4||Pending.Num()>19)&&Time>NextThud){
  Sound(Rumble,.21,Seed.FRandRange(.91f,1.05f));NextThud=Time+3.45;
 }
 Gather(3,mark);
 if(released)Flush();
 Gather(4,mark);
 double dt=FMath::Clamp(Time-LastSim,0.,.07);LastSim=Time;BusyCount=0;
 for(auto& pair:Debris){
  auto& item=pair.Value;
  auto* body=item.Body;
  if(item.Resting)continue;
  if(!body->RigidBodyIsAwake()){
   if(!Series&&!item.Muted){body->SetNotifyRigidBodyCollision(false);item.Muted=true;}
   item.Sample=V::ZeroVector;item.Measure=-1.;item.Quiet=0.;item.Still=0.;continue;
  }
  item.Sample=body->GetPhysicsLinearVelocity();BusyCount++;
  // A dense pile can squeeze a corner below the display plinth during
  // a substep. Project only deep penetrations using the actual convex vertices.
  V pivot=body->GetComponentLocation();
  const double surface=BasinTiles.IsEmpty()?14.:FloorAt(pivot);
  if(pivot.Z<item.CheckHeight+(surface-14.)){
   auto rot=body->GetComponentQuat();double bottom=pivot.Z;
   for(auto& vertex:item.Shape)bottom=FMath::Min(bottom,pivot.Z+rot.RotateVector(vertex).Z);
   if(bottom<surface-30.||pivot.Z<surface-13.){
    pivot.Z+=surface+.6-bottom;
    body->SetWorldLocation(pivot,false,nullptr,ETeleportType::TeleportPhysics);
    item.Sample.Z=FMath::Max(0.,item.Sample.Z);
    body->SetPhysicsLinearVelocity(item.Sample);
    body->SetPhysicsAngularVelocityInDegrees(body->GetPhysicsAngularVelocityInDegrees()*.66);
    Recovered++;
   }
  }
  if(body->GetComponentLocation().Z<surface-51.&&!item.Traced){
   item.Traced=true;
   FBox contact=body->GetBodyInstance()->GetBodyBounds();
   UE_LOG(LogTemp,Warning,TEXT("FLOOR_LOSS id=%d tag=%d role=%d gen=%d initial=%s tick=%d age=%.2f velocity=%s position=%s extent=%s hull=%d mass=%.3f contact=(%.1f,%.1f) previous=%.3f"),pair.Key,item.Tag,item.Role,item.Generation,*item.Started.ToString(),Frame,Time-item.Born,*item.Sample.ToString(),*body->GetComponentLocation().ToString(),*item.LocalBounds.GetExtent().ToString(),item.HullN,body->GetMass(),contact.Min.Z,contact.Max.Z,item.LastTouch);
  }
  double lin=item.Sample.SizeSquared();
  // Disabling callbacks does not disable contacts, solve, gravity or picking.
  // Reactivate notifications when a quiet object moves, falls or is hit again.
  const bool slow=lin<37.*37.;
  if(!Series){
   if(item.Muted&&(!slow||Time-item.LastTouch>1.27)){
    body->SetNotifyRigidBodyCollision(true);item.Muted=false;
   }
   if(item.CanSweep){
    bool sweep=item.Sweeping?lin>108.*108.:lin>210.*210.;
    if(sweep!=item.Sweeping){body->SetUseCCD(sweep);item.Sweeping=sweep;}
   }
  }
  bool touching=Time-item.LastTouch<.17||(item.Muted&&Time-item.LastTouch<1.27&&lin<18.*18.);
  bool quiet=slow&&touching&&body->GetPhysicsAngularVelocityInDegrees().SizeSquared()<24.*24.;
  item.Still=quiet?item.Still+dt:0.;
  if(!Series&&!item.Muted&&item.Still>.085&&Time-item.LastTouch<.12){
   body->SetNotifyRigidBodyCollision(false);item.Muted=true;
  }
  if(item.Damp&&(lin>65.*65.||(!touching&&Time-item.LastTouch>.19))){
   item.Damp=false;body->SetLinearDamping(.201f);body->SetAngularDamping(.955f);
  }
  if(!item.Damp&&item.Still>.22){
   item.Damp=true;body->SetLinearDamping(3.15f);body->SetAngularDamping(6.77f);
  }
  if(item.Measure<0.||Time-item.Measure>=.205){
   V current=body->GetComponentLocation();FQuat orientation=body->GetComponentQuat();
   if(item.Measure>=0.&&touching&&
     V::DistSquared(item.Observed,current)<1.65*1.65&&orientation.AngularDistance(item.Turn)<.030){
    item.Quiet+=Time-item.Measure;
   }else item.Quiet=0.;
   item.Measure=Time;item.Observed=current;item.Turn=orientation;
  }
  // Only park bodies already stationary on a contact, never mid-fall.
  // Preserve their real pose, geometry, blocking shape, mass and pick ID.
  // Leaving rest is driven by a strong collision, a local cut, or loss of support.
  if(item.Quiet>(Series?.81:Debris.Num()>MaxBodies*.74?.42:.60)&&touching&&lin<18.*18.&&Time-item.Born>(Series?1.24:1.03)){
   body->SetPhysicsLinearVelocity(V::ZeroVector);body->SetPhysicsAngularVelocityInDegrees(V::ZeroVector);
   if(!Series&&!item.Muted){body->SetNotifyRigidBodyCollision(false);item.Muted=true;}
   body->SetSimulatePhysics(false);
   body->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
   item.Resting=true;item.Still=0.;item.Sample=V::ZeroVector;RestCount++;RestEvents++;
  }
 }
 Gather(5,mark);
 if(Series||spent()<3.51||Time>=PackLatest){PackLatest=Time+.103;Archive();}
 Gather(6,mark);
 if(spent()<4.21||Stock.Num()>RestBudget+45)Compact();
 Gather(7,mark);
 LastPhysics=(FPlatformTime::Seconds()-start)*1000.;
 for(auto& cloud:DustCloud){
  double age=Time-cloud.Start;
  if(age<0||age>=cloud.Duration){
   if(cloud.Card->IsVisible())cloud.Card->SetVisibility(false);
   continue;
  }
  if(GpuMist)continue;
  double u=age/cloud.Duration,sz=cloud.Scale*(.21+sqrt(u)*1.29);
  V p=cloud.Pos+cloud.Drift*sqrt(age);
  FRotator face=(Eye-p).Rotation();face.Roll=cloud.Spin+u*31.;
  cloud.Card->SetWorldLocationAndRotation(p,face);cloud.Card->SetWorldScale3D(V(1,sz,sz*.91));
  cloud.Ink->SetScalarParameterValue(TEXT("Opacity"),float(.46*smooth(u*8.)*smooth(1.-u)));
  cloud.Card->SetVisibility(true);
 }
}
void FTableau::StartTestSequence(const FTarget& spot){
 if(!Wave.IsEmpty()){Wave.Reset();UE_LOG(LogTemp,Display,TEXT("WAVE_STOP frame=%d"),Frame);return;}
 // One interactive sweep. Each event samples the currently visible mesh
 // (including moving debris) rather than replaying preset hit identifiers.
 const V side=FRotator(0,Yaw,0).RotateVector(V(0,1,0));
 const V fwd=FRotator(0,Yaw,0).Vector();
 double step=Size==0?840.:Size==1?1370.:1850.;
 WaveCount=12;
 for(int i=0;i<WaveCount;i++){
  int row=i/4,col=row%2?3-i%4:i%4;
  V p=spot.Pos+step*(side*(col-1.5+Seed.FRandRange(-.14f,.14f))+fwd*(row-.66+Seed.FRandRange(-.12f,.12f)));
  Wave.Add({p,Time+i*.346,step*(.82+.16*Seed.FRand())});
 }
 UE_LOG(LogTemp,Display,TEXT("WAVE_START frame=%d steps=%d"),Frame,Wave.Num());
}
