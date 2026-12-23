 if(FParse::Param(FCommandLine::Get(),TEXT("BasinTest"))){
  const V field=W(126.25,0.,288.9);
  static V first=V::ZeroVector;
  static double low=0.;
  auto key=[&](FKey k){Key(k,IE_Pressed);Key(k,IE_Released);};
  auto view=[&](V p,double yaw,double tilt,double dist){Look=Goal=p;Yaw=yaw;Pitch=tilt;Range=Distance=dist;};
  if(Frame==1){view(field,24.,49.,179.);SelectMode(0);key(EKeys::Tab);key(EKeys::Tab);key(EKeys::Three);}
  if(Frame==21){
   FTarget site;bool ok=Pick(FVector2D(Width*.5,Height*.5),site);
   first=site.Pos;fireMouse(.5,.5);
   RecordQA(FString::Printf(TEXT("BASIN_START mode=%d size=%d picked=%d fired=%d"),Mode,Size,int(ok),Shot));
  }
  auto recordBowl=[&](const TCHAR* at){
   FTarget target;
   bool pick=Ray(first+V(0.,0.,7800.),V(0,0,-1),target);
   int below=0,detached=0;
   for(auto& obj:Debris)below+=int(obj.Value.Body->GetComponentLocation().Z<-40.);
   for(auto& obj:Stock)below+=int(obj.Value.WorldBox.GetCenter().Z<-40.);
   for(auto& t:Tiles)detached+=int(t.Saved.IsValid());
   double high=14.;
   for(auto& v:Topography)high=FMath::Max(high,double(v.Value.Z));
   RecordQA(FString::Printf(TEXT("BASIN_%s pits=%d height=%.1f pick=%d rayZ=%.1f rim=%.1f changed=%d tiles=%d rocks=%d floorEvents=%d below=%d live=%d buried=%d carve=%.2f ms=%.2f"),
     at,BasinHits,FloorAt(first),int(pick),target.Pos.Z,high,detached,BasinTiles.Num(),BasinBodies,BasinSplashes,below,Debris.Num(),Recovered,LastCarve,BasinElapsed));
  };
  if(Frame==98){recordBowl(TEXT("IMPACT"));view(field,18.,33.,398.);}
  if(Frame==260)view(field,-31.,38.,453.);
  if(Frame==401)view(field,-53.,58.,173.);
  if(Frame==600)view(field,-59.,58.,121.);
  if(Frame==683){low=FloorAt(first);recordBowl(TEXT("GROUND"));key(EKeys::Q);}
  if(Frame==687){Mouse=FVector2D(Width*.5,Height*.5);key(EKeys::N);}
  if(Frame==795){
   recordBowl(TEXT("REPEAT"));RecordQA(FString::Printf(TEXT("SECOND depth=%d hotkey=%d"),int(FloorAt(first)<low-5.),int(Mode==1&&BasinHits==2)));
   key(EKeys::R);
   RecordQA(FString::Printf(TEXT("RECOVER ground=%d flat=%d clean=%d"),
     int(Ground->GetCollisionEnabled()==ECollisionEnabled::PhysicsOnly),int(FloorAt(first)==14.),
     int(BasinTiles.IsEmpty()&&BasinContacts.IsEmpty()&&GravelQueue.IsEmpty()&&Debris.IsEmpty()&&Stock.IsEmpty())));
   view(W(192,9.,115),9.,39.,208.);
  }
  if(Frame==814){SelectMode(3);key(EKeys::Three);}
  if(Frame==863){
   FTarget site;Pick(FVector2D(Width*.5,Height*.5),site);first=site.Pos;
   Mouse=FVector2D(Width*.5,Height*.5);key(EKeys::SpaceBar);
  }
  if(Frame==953)view(W(192,6.,115),-24.,31.,354.);
  if(Frame==1202)view(W(192,6.,115),-43.,47.,175.);
  if(Frame==1380)view(W(192,6.,115),41.,61.,155.);
  if(Frame==1530){recordBowl(TEXT("STRUCTURE"));Report(TEXT("structure"));key(EKeys::R);Home();}
  if(Frame==1540){SelectMode(2);Size=1;key(EKeys::B);}
  if(Frame==1700){
   RecordQA(FString::Printf(TEXT("SEPARATE auto=%d giant=%d"),int(StormDone>0),BasinHits));
   key(EKeys::B);key(EKeys::R);SelectMode(3);Size=0;
   view(field,24.,58.,105.);
  }
  if(Frame==1720)fireMouse(.5,.5);
  if(Frame==1830){first=field;recordBowl(TEXT("SMALL"));key(EKeys::R);Size=1;}
  if(Frame==1860)fireMouse(.5,.5);
  if(Frame==2160){recordBowl(TEXT("MEDIUM"));key(EKeys::R);Home();}
  if(Frame==2210){RecordQA(TEXT("BASIN_END"));FPlatformMisc::RequestExit(false);}
  return;
 }
