void FTableau::Report(const TCHAR* label){
 int active=0,rest=0,peers=0,solid=0,lost=0,left=0,changed=0,torn=0,floors=0,walls=0;
 double top=0.,low=1e9;
 for(auto& pair:Debris){
  auto& c=pair.Value;auto b=c.Body;solid+=b->IsSimulatingPhysics();
  active+=b->RigidBodyIsAwake();peers+=int(c.Supported);
  rest+=b->GetPhysicsLinearVelocity().Size()<9.;
  V pos=b->GetComponentLocation();
  top=FMath::Max(top,pos.Z);low=FMath::Min(low,pos.Z);
  if(c.Role==1)walls++;if(c.Role==2)floors++;
 }
 for(auto& pair:Stock){auto& s=pair.Value;walls+=s.Role==1;floors+=s.Role==2;rest++;V p=s.WorldBox.GetCenter();top=FMath::Max(top,p.Z);low=FMath::Min(low,p.Z);}
 for(auto& g:Houses)if(g.Active){lost+=g.Lost;torn+=g.Severed;}
 for(auto& t:Tiles){if(t.Tag==26&&t.Live())left++;if(t.Saved)changed++;}
 UE_LOG(LogTemp,Display,TEXT("METRIC [%s] tick=%d shots=%d lost=%d retained26=%d changed=%d seams=%d pending=%d chunks=%d walls=%d slabs=%d sim=%d awake=%d slow=%d touch=%d floor=%d stack=%d audio=%d all=%d convex=%d split=%d direct=%d secondary=%d recut=%d low_z=%.0f high_z=%.0f rests=%d cached=%d reactivated=%d projections=%d"),
 label,Frame,Shot,lost,left,changed,torn,Pending.Num(),Debris.Num()+Stock.Num(),walls,floors,solid,active,rest,peers,FloorHits,StackHits,ImpactSounds,DynamicMade,ConvexMade,CutTotal,DirectSplits,Secondary,Refractures,Debris.IsEmpty()&&Stock.IsEmpty()?0.:low,top,RestEvents,RestCount,Woken,Recovered);
}
void FTableau::Audit(){
 if(TestMode){UITest();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("GrainPass"))){
  // Neutral backdrop outside the model. Every moving pixel comes from the GPU.
  Goal=Look=V(-25900.,0.,704.);Range=Distance=27.;Yaw=46.;Pitch=19.;
  if(Frame==23){
   FTarget test;test.Pos=Look-V(0.,0.,261.);test.Normal=V::UpVector;test.Radius=425.;
   TArray<FCutFace> faces;
   const C paint(.96f,.62f,.36f);
   faces.Add({{test.Pos+V(18.,72.,-21.),test.Normal,paint},
              {test.Pos+V(-101.,-8.,12.),test.Normal,paint},
              {test.Pos+V(82.,-71.,9.),test.Normal,paint}});
   TArray<double> weights={1.};EmitCinders(test,faces,weights,77);
  }
  if(Frame==84)ContactDust(Look-V(0,0,272.),.92);
  if(Frame==230){
   RetireCinders(true);
   for(int k=0;k<5;k++)ContactDust(Look+V(40.,(k-2)*196.,-92.),.93);
  }
  if(Frame==249){
   auto* c=DustCloud[1].Card;
   RecordQA(FString::Printf(TEXT("MIST on=%d active=%d visible=%d radius=%.2f worldTime=%.3f elapsed=%.3f"),int(GpuMist),CloudCursor,int(c->IsVisible()),double(c->Bounds.SphereRadius),double(World->GetTimeSeconds()),Time-DustCloud[1].Start));
  }
  if(Frame==25||Frame==382)RecordQA(FString::Printf(TEXT("GPU_GRAINS tick=%d count=%d bodies=%d active=%d"),Frame,GrainCount,Chips.Num(),Debris.Num()));
  if(Frame==25||Frame==382)UE_LOG(LogTemp,Display,TEXT("GPU_GRAINS tick=%d count=%d bodies=%d active=%d"),Frame,GrainCount,Chips.Num(),Debris.Num());
  if(Frame==385)FPlatformMisc::RequestExit(false);
  return;
 }
 auto setView=[&](double angle,double elevation,double dist){
  Goal=Look=W(192,10.5,115);Pitch=elevation;Yaw=angle;Range=Distance=dist;
 };
 auto fireMouse=[&](double x,double y){
  Mouse=FVector2D(Width*x,Height*y);
  Key(EKeys::LeftMouseButton,IE_Pressed);Key(EKeys::LeftMouseButton,IE_Released);
 };
 #include "BasinTest.inl"
 #include "Coverage.inl"
 if(FParse::Param(FCommandLine::Get(),TEXT("Settle"))){
  if(Frame==3){Mode=2;Wide=true;setView(-12.,39.,100.);Size=2;}
  if(Frame==32)fireMouse(.5,.5);
  if(Frame%180==0&&Frame)Report(TEXT("settle"));
  if(Frame==1050)setView(-9.,22.,91.);
  if(Frame==1940){Mode=0;Wide=false;fireMouse(.45,.56);}
  if(Frame==2260){Report(TEXT("final"));Reset();}
  if(Frame>=2275){UE_LOG(LogTemp,Display,TEXT("SETTLE_END"));FPlatformMisc::RequestExit(false);}
  return;
 }
 if(Frame==3){Mode=1;Wide=true;setView(6.,16.,90.);}
 if(Frame==20||Frame==77||Frame==134)fireMouse(.49,.41);
 if(Frame==288)Report(TEXT("overlap"));
 if(Frame==298){Reset();Report(TEXT("resetA"));}
 if(Frame==313||Frame==370||Frame==427)fireMouse(Frame==313?.33:Frame==370?.65:.48,.58);
 if(Frame==581)Report(TEXT("spread"));
 if(Frame==590)setView(-27.,34.,83.);
 if(Frame==625){
  Mode=0;Wide=false;
  bool good=false;
  for(int y=0;y<=17&&!good;y++)for(int x=0;x<=18&&!good;x++){
   FVector2D probe(Width*(.26+x*.026),Height*(.43+y*.021));
   FTarget p;
   if(Pick(probe,p)&&p.BodyID>0&&(Debris.Contains(p.BodyID)?Debris[p.BodyID].LocalBounds:Stock[p.BodyID].WorldBox).GetExtent().GetMax()>65.){
    Mouse=probe;ClickAt(p);good=true;
    RecordQA(FString::Printf(TEXT("PICK_LOOSE id=%d tag=%d"),p.BodyID,p.Tag));
    UE_LOG(LogTemp,Display,TEXT("PICK_LOOSE id=%d tag=%d"),p.BodyID,p.Tag);
   }
  }
  if(!good)UE_LOG(LogTemp,Warning,TEXT("PICK_LOOSE miss"));
 }
 if(Frame==728){RecordQA(FString::Printf(TEXT("RECUT split=%d secondary=%d floor=%d stack=%d"),Refractures,Secondary,FloorHits,StackHits));Report(TEXT("recut"));Reset();setView(-7.,43.,104.);}
 if(Frame==752){Mode=2;Wide=true;Mouse=FVector2D(Width*.5,Height*.5);Key(EKeys::B,IE_Pressed);}
 if(Frame==1000)setView(-16.,19.,83.);
 if(Frame==1130&&Infinite)EndStorm();
 if(Frame==1155)Report(TEXT("sweep"));
 if(Frame==1250)setView(23.,35.,72.);
 if(Frame==1390)Report(TEXT("rest"));
 if(Frame==1408){Mode=1;Wide=true;fireMouse(.52,.56);}
 if(Frame==1650){Report(TEXT("repeat"));Reset();setView(6.,16.,90.);Report(TEXT("resetB"));}
 if(Frame>=1686){RecordQA(TEXT("AUDIT_END"));UE_LOG(LogTemp,Display,TEXT("AUDIT_END"));FPlatformMisc::RequestExit(false);}
}
