 if(FParse::Param(FCommandLine::Get(),TEXT("Stress"))||FParse::Param(FCommandLine::Get(),TEXT("SweepTest"))){
  const bool longTest=FParse::Param(FCommandLine::Get(),TEXT("Stress"));
  static int stopAt=-1,shotsAtStop=-1,goal=FParse::Param(FCommandLine::Get(),TEXT("Marathon"))?1620:longTest?325:60;
  if(Frame==12){Home();Size=FParse::Param(FCommandLine::Get(),TEXT("Detail"))?2:1;Key(EKeys::B,IE_Pressed);}
  if(Infinite&&StormDone>=goal&&stopAt<0){
   Key(EKeys::B,IE_Pressed);stopAt=Frame;shotsAtStop=Hits;Report(TEXT("paused"));
  }
  if(Frame%600==0&&Frame){
   Report(TEXT("loop"));
   RecordQA(FString::Printf(TEXT("cycle=%d hits=%d lap=%d parked=%d active=%d queued=%d joined=%d MiB=%.1f stack=%d recut=%d"),Frame,StormDone,Lap,Stock.Num(),Debris.Num(),Pending.Num(),Clustered,UsedRam,StackHits,Refractures));
  }
  if(stopAt>0&&Frame==stopAt+135){
   RecordQA(FString::Printf(TEXT("GLOBAL_CHECK stopped=%d stable=%d total=%d passes=%d"),int(!Infinite),int(Hits==shotsAtStop),StormDone,Lap));
   UE_LOG(LogTemp,Display,TEXT("GLOBAL_CHECK stopped=%d stable=%d total=%d passes=%d"),int(!Infinite),int(Hits==shotsAtStop),StormDone,Lap);
   Key(EKeys::B,IE_Pressed);
  }
  if(stopAt>0&&Frame==stopAt+201){
   bool active=Infinite&&StormDone>0;Key(EKeys::B,IE_Pressed);Reset();
   RecordQA(FString::Printf(TEXT("STRESS_END restart=%d idle=%d clean=%d ticks=%d"),int(active),int(!Infinite),int(Debris.IsEmpty()&&Stock.IsEmpty()&&Piles.IsEmpty()&&Pending.IsEmpty()&&VisualCount()==0),Frame));
   UE_LOG(LogTemp,Display,TEXT("STRESS_END restart=%d idle=%d clean=%d ticks=%d"),int(active),int(!Infinite),int(Debris.IsEmpty()&&Stock.IsEmpty()&&Piles.IsEmpty()&&Pending.IsEmpty()),Frame);
   FPlatformMisc::RequestExit(false);
  }
  if(Frame>=(goal>1000?78000:17200)){UE_LOG(LogTemp,Error,TEXT("STRESS scheduling timeout"));FPlatformMisc::RequestExit(false);}
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("ProbeGroups"))){
  static int checked=0,touched=0,kinds=0,gravity=0,restores=0,valid=0;
  int g=1+Frame/25;
  int phase=Frame%25;
  if(g>=45){
   RecordQA(FString::Printf(TEXT("COVERAGE groups=%d picked=%d clipped=%d structural=%d dynamic=%d reset=%d"),checked,valid,touched,kinds,gravity,restores));
   UE_LOG(LogTemp,Display,TEXT("COVERAGE groups=%d picked=%d clipped=%d structural=%d dynamic=%d reset=%d"),checked,valid,touched,kinds,gravity,restores);
   FPlatformMisc::RequestExit(false);return;
  }
  auto& h=Houses[g];
  if(phase==1){
   checked++;kinds+=int(Structure(g));FTarget p;
   bool ok=false;
   // Select from the triangles of the real model, never from an address table.
   for(int id:h.Indices){
    auto& d=Tiles[id].Data;int best=-1;double area=0.;
    for(int z=0;z+2<d.Ind.Num();z+=3){
     V a=d.Pt[d.Ind[z]],b=d.Pt[d.Ind[z+1]],c=d.Pt[d.Ind[z+2]];
     if(g==12&&FMath::Min3(a.Z,b.Z,c.Z)< -18.)continue;
     double v=(b-a).Cross(c-a).SizeSquared();
     if(v>area){area=v;best=z;}
    }
    if(best<0)continue;
    V a=d.Pt[d.Ind[best]],b=d.Pt[d.Ind[best+1]],c=d.Pt[d.Ind[best+2]];
    V n=(b-a).Cross(c-a).GetSafeNormal(),mid=(a+b+c)/3.;
    if(Ray(mid+n*.10,-n,p)&&p.Tag==g){ok=true;break;}
   }
   if(ok){
    valid++;
    Goal=Look=p.Pos;Yaw=5.;Pitch=32.;Range=Distance=75.;
    p.Radius=Structure(g)?667.:191.;p.Wide=Structure(g);Carve(p);
   }
  }
  if(phase==23){
   bool clipped=false,falling=false;
   for(int id:h.Indices)if(Tiles[id].Saved){clipped=true;break;}
   for(auto& pair:Debris)if(pair.Value.Tag==g&&pair.Value.Body->IsSimulatingPhysics()){falling=true;break;}
   touched+=int(clipped);gravity+=int(falling&&Structure(g));
   UE_LOG(LogTemp,Display,TEXT("CHECK_MESH tag=%d clipped=%d dynamic=%d rigid=%d"),g,int(clipped),int(falling),Debris.Num());
   Reset();
   bool restored=Pending.IsEmpty()&&Debris.IsEmpty()&&Bodies.IsEmpty()&&Fixtures.IsEmpty()&&RestCount==0;
   for(auto& t:Tiles)if(t.Saved||t.Queued||!t.Data.Ind.Num())restored=false;
   restores+=int(restored);
  }
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("LargeTest"))){
  if(Frame==3){Mode=1;Wide=true;setView(4.,18.,104.);Size=2;}
  if(Frame==30||Frame==102||Frame==174||Frame==246||Frame==318||Frame==390){
   int which=(Frame-30)/72;
   const double xx[]={.27,.68,.485,.58,.37,.751};
   const double yy[]={.56,.49,.48,.61,.63,.53};
   fireMouse(xx[which],yy[which]);
  }
  if(Frame==560)setView(-13.,33.,100.);
  if(Frame%120==0&&Frame>0)Report(TEXT("large"));
  if(Frame==1160){Report(TEXT("large_end"));FPlatformMisc::RequestExit(false);}
  return;
 }
