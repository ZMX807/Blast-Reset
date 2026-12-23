// Fixed-step camera tracks shared by production rendering and contact sheets.
void FTableau::BuildFilm(double t){
 if(Drawing)Drawing->SetScalarParameterValue(TEXT("Opacity"),float(1.-smooth((t-41.)/103.)));
 for(auto& shared:Batches){
  auto& b=Tiles[shared.Members[0]];
  int id=b.Tag;
  if(id==12)continue;
  bool building=Structure(id);
  double delay=0,duration=1.6;
  if(ShotID==1){
   delay=building?(.86+.52*FMath::Sin(id*3.87)+.43*FMath::Cos(id*1.03)):-.25+(id%6)*.117;
   if(id==9||id==4||id==8||id==25)delay=15;
   if(id==15||id==16)delay+=1.25;
   duration=building?2.18:1.21;
  }else if(ShotID==2){
   if(id==4||id==25){delay=15;}else if(id==8){delay=.7;}else if(id==9){delay=.28;duration=2.46;}else continue;
  }else if(ShotID==3){
   if(id==4){delay=.05;duration=2.05;}
   else if(id==25){delay=.43;duration=1.46;}else continue;
  }else continue;
  auto& h=Houses[id];
  if(!building)delay+=.21*sat((b.Bounds.GetCenter().Y+28500.)/50000.);
  if(building&&ShotID==1)delay+=.47*sat((b.Bounds.GetCenter().Y+25500.)/57000.);
  double u=smooth((t/60.-delay)/duration);
  b.Model->SetVisibility(u>.0001);
  double height=FMath::Max(60.,h.Bounds.Max.Z+34.);
  b.Model->SetWorldLocation(V(0,0,-height*(1.-u)));
 }
}
void FTableau::Director(){
 int n=Frame-48+Offset;
 if(n>=MaxFrames+Offset){
  if(Shot)Report(TEXT("film"));
  if(ShotID>=14)UE_LOG(LogTemp,Display,TEXT("GALLERY_FINISH lens=%d frames=%d twin=%d coverage=%d passes=%d finished=%d"),ShotID,n,TwinTakes,StormTotal,Lap,StormDone);
  UE_LOG(LogTemp,Display,TEXT("FILM_FINISHED lens=%d frames=%d"),ShotID,MaxFrames);
  FPlatformMisc::RequestExit(false);return;
 }
 if(ShotID>=14&&ShotID<=16){GalleryTrack(n);return;}
 double f=FMath::Max(0,n);
 auto cut=[&](int start){if(n==start&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();};
 auto view=[&](V look,double yaw,double pitch,double dist,double fov=55.){
  Goal=Look=look;Yaw=yaw;Pitch=pitch;Distance=Range=dist;Fov=fov;
 };
 auto u=[&](double a,double b){return sat((f-a)/(b-a));};
 auto click=[&](double x,double y){
  Mouse=FVector2D(Width*x,Height*y);
  Key(EKeys::LeftMouseButton,IE_Pressed);Key(EKeys::LeftMouseButton,IE_Released);
 };
 auto setMode=[&](int m,int size){
  if(Mode!=m)SelectMode(m);
  Size=size;
 };
 auto findLoose=[&](double dx,double dy){
  for(int j=0;j<=80;j++){
   double angle=j*2.39996,r=.024*sqrt(double(j));
   double x=dx+cos(angle)*r,y=dy+sin(angle)*r;
   FTarget p;
   if(!Pick(FVector2D(Width*x,Height*y),p)||p.BodyID<=0)continue;
   auto* b=Debris.Find(p.BodyID);if((b?b->LocalBounds:Stock[p.BodyID].WorldBox).GetExtent().GetMax()<64.)continue;
   Mouse=FVector2D(Width*x,Height*y);
   ClickAt(p);UE_LOG(LogTemp,Display,TEXT("REEL_REVISIT frame=%d body=%d cached=%d"),n,p.BodyID,int(!b||b->Resting));return;
  }
  click(dx,dy);
 };
 static V plume=V::ZeroVector;
 static V closeUp=V::ZeroVector;
 auto canopy=[&](){
  if(SkyBurst.Live&&plume.IsNearlyZero())plume=SkyBurst.Pos;
  return plume.IsNearlyZero()?V::ZeroVector:plume;
 };
 auto rubble=[&](){
  if(!closeUp.IsNearlyZero())return closeUp;
  int count=-1;
  for(auto& pair:Piles){
   auto& pile=pair.Value;
   int score=pile.Keys.Num();
   if(score<=count||!pile.WorldBox.IsValid)continue;
   count=score;closeUp=pile.WorldBox.GetCenter();
  }
  if(count<0)closeUp=canopy();
  return closeUp;
 };
 if(ShotID<=3)BuildFilm(f);
 switch(ShotID){
  case 1:{
   double a=u(0,360);view(W(333+28*a,3,229-14*a),-16+22*a,62-17*a,844-174*a,57);
   break;
  }
  case 2:{
   double a=u(0,300);view(W(413+18*a,10,253),-41+40*a,29-20*a,211-79*a,57);
   break;
  }
  case 3:{
   double a=u(0,240);view(W(423.46,2.12+1.04*(1.-a),145.),4.4-10.6*a,8.-4.6*a,23.-14.4*smooth(a),49.);
   break;
  }
  case 4:{
   double a=u(0,300);view(W(415+15*a,15,269),-18+24*a,2.8+12*a,76+69*a,54);break;
  }
  case 5:{
   double a=u(0,300);view(W(351,5,225),21-24*a,31+23*a,589+165*a,58);break;
  }
  case 6:{
   cut(127);cut(261);cut(405);cut(553);cut(711);
   if(f<127){double a=u(0,127);view(W(192,10.5,115),9.-6.*a,20.-5.*a,108.-11.*a,58.);}
   else if(f<261){double a=u(127,261);view(W(192,11.,115),-16.+13.*a,12.+8.*a,96.+5.*a,57.);}
   else if(f<405){double a=u(261,405);view(W(192,9.,115),6.+18.*a,37.+15.*a,100.+8.*a,54.);}
   else if(f<553){double a=u(405,553);view(W(192,8.,115),-10.-17.*a,20.+14.*a,102.+11.*a,57.);}
   else if(f<711){double a=u(553,711);view(W(192,5.,115),20.+31.*a,51.+15.*a,80.+14.*a,52.);}
   else {double a=u(711,900);view(W(193,3.35,115),-50.+29.*a,16.+13.*a,68.+17.*a,54.);}
   if(n==34){setMode(0,2);click(.414,.465);}
   if(n==94){setMode(1,2);click(.285,.54);}
   if(n==167)click(.703,.54);
   if(n==237)click(.497,.49);
   if(n==306)click(.605,.58);
   if(n==382)click(.37,.55);
   if(n==444)click(.728,.493);
   break;
  }
  case 7:{
   // Go from the tabletop silhouette into a side-on shot of the turning clouds.
   cut(135);cut(290);cut(437);cut(569);cut(756);
   if(f<135){double a=u(0,135);view(W(333,24+19*a,226),-16.+14.*a,47.-22.*a,762.-154.*a,58.);}
   else if(f<290){double a=u(135,290);view(canopy()+V(0,0,5180.+1730.*a),-43.+36.*a,9.-4.*a,357.+85.*a,56.);}
   else if(f<437){double a=u(290,437);view(canopy()+V(0,0,5630.),54.-24.*a,23.+16.*a,484.+98.*a,58.);}
   else if(f<569){double a=u(437,569);view(W(337,27,219),-4.+14.*a,50.+15.*a,695.+73.*a,60.);}
   else if(f<756){double a=u(569,756);view(rubble()+V(0,0,268.),-36.+41.*a,38.-17.*a,86.-20.*a,54.);}
   else {double a=u(756,900);view(rubble()+V(0,0,195.),40.+22.*a,15.+24.*a,77.+22.*a,53.);}
   if(n==27){setMode(2,2);Key(EKeys::B,IE_Pressed);}
   if(n==552&&Infinite)Key(EKeys::B,IE_Pressed);
   if(n==646){setMode(0,2);findLoose(.5,.54);}
   break;
  }
  case 8:{
   cut(118);cut(250);cut(386);cut(484);
   if(f<118){double a=u(0,118);view(W(332,23,229),17.-19.*a,31.-13.*a,630.-105.*a,55.);}
   else if(f<250){double a=u(118,250);view(canopy()+V(0,0,4350.+1950.*a),47.-18.*a,10.-5.*a,319.+105.*a,58.);}
   else if(f<386){double a=u(250,386);view(canopy()+V(0,0,4270.),-22.+17.*a,28.+21.*a,585.+94.*a,57.);}
   else if(f<484){double a=u(386,484);view(rubble()+V(0,0,327.),10.+31.*a,26.-16.*a,88.-22.*a,56.);}
   else {double a=u(484,570);view(W(331,17,226),-18.+6.*a,39.+8.*a,678.+101.*a,58.);}
   if(n==19){setMode(2,2);Key(EKeys::B,IE_Pressed);}
   if(n==379&&Infinite)Key(EKeys::B,IE_Pressed);
   break;
  }
  case 9:{
   double a=u(0,288);view(W(425,9.-1.15*a,380.+7.*a),-16.+24*a,31.-22.*a,110.-51.*a,56.);break;
  }
  case 11:{
   double a=u(0,162);view(W(392,12,273),19.-21.*a,12.+6.*a,48.+15.*a,53.);
   if(n==26){setMode(0,1);click(.512,.51);}
   break;
  }
  case 13:{
   // Player controls, stitched camera cuts and original engine audio events.
   // The first 48 warm-up frames are never sent to the film.
   for(int edit:{180,450,555,738,942,1140,1302,1464,1614,1710})cut(edit);
   const V field=W(126.25,0.,288.9);
   auto down=[&](FKey key){Key(key,IE_Pressed);};
   auto up=[&](FKey key){Key(key,IE_Released);};
   auto tap=[&](FKey key){down(key);up(key);};
   if(f<180.){
    const double a=u(0,180);
    view(W(191.8,11.-2.*a,115.),-12.+24.*a,23.-5.*a,111.-29.*a,55.);
    Mouse=FVector2D(Width*(.46+.063*smooth(u(78,144))),Height*(.487-.036*smooth(u(14,66))));
    if(n==40||n==125)click(Mouse.X/Width,Mouse.Y/Height);
    if(n==103)tap(EKeys::Tab);
   }else if(f<450.){
    if(n==180){tap(EKeys::V);down(EKeys::W);down(EKeys::LeftShift);Size=1;}
    if(n==222)tap(EKeys::SpaceBar);
    if(n==276)up(EKeys::LeftShift);
    if(n==299)down(EKeys::D);
    if(n==324){up(EKeys::W);up(EKeys::D);down(EKeys::RightMouseButton);}
    if(n==353)click(.5,.5);
    if(n==371)up(EKeys::RightMouseButton);
    if(n==378)down(EKeys::A);
    if(n==439)up(EKeys::A);
    WalkYaw=4.6-8.5*smooth(u(183,284))+32.*smooth(u(280,357))-9.*smooth(u(363,447));
    WalkPitch=3.5+3.5*smooth(u(180,255))-10.1*smooth(u(263,356))+9.*smooth(u(360,450));
   }else if(f<738.){
    // Two elevations in a single climb. The camera looks away from
    // the wall only after the actual traversal has finished pulling up.
    if(n==450||n==555){
     ParkControls();GroundReset();
     Walker=V(14586.5,-16211.7,n==450?14.:1592.);
     FootHeight=Walker.Z;WalkYaw=0.;WalkPitch=14.;Grounded=n==450;
     down(EKeys::SpaceBar);
     if(n==555)PressedJump=Time-.25;
    }
    if(n==686)up(EKeys::SpaceBar);
    WalkPitch=10.+8.*smooth(u(450,555))-29.*smooth(u(568,677));
    WalkYaw=-6.+13.*smooth(u(450,555))+116.*smooth(u(665,746));
    if(n==681)down(EKeys::W);
    if(n==725)up(EKeys::W);
   }else if(f<1140.){
    if(n==738){
     tap(EKeys::G);FlightEye=V(-19700.,4100.,9100.);
     SpeedLevel=3;down(EKeys::W);down(EKeys::D);
    }
    if(n==820){up(EKeys::D);down(EKeys::SpaceBar);}
    if(n==890)up(EKeys::SpaceBar);
    if(n==942){
     ParkControls();FlightEye=V(-9300.,-18700.,7010.);
     SpeedLevel=2;down(EKeys::W);down(EKeys::LeftShift);
    }
    if(n==1062){up(EKeys::LeftShift);down(EKeys::SpaceBar);}
    if(n==1138){up(EKeys::W);up(EKeys::SpaceBar);}
    if(f<942.){
     FlightYaw=13.5-39.*smooth(u(740,949));
     FlightPitch=-19.5-16.*smooth(u(743,902));
    }else{
     FlightYaw=54.-47.*smooth(u(943,1140));
     FlightPitch=-16.+7.*smooth(u(954,1056))-20.*smooth(u(1060,1140));
    }
   }else if(f<1464.){
    if(n==1140){tap(EKeys::V);SelectMode(3);Size=2;GuideUntil=0.;}
    if(f<1302.){
     double a=u(1140,1302);
     view(field+V(0.,0.,325.+2850.*smooth(u(1195,1301))),-25.+36.*a,43.-17.*a,271.+185.*smooth(u(1195,1302)),58.);
    }else{
     double a=u(1302,1464);
     view(field+V(0,0,5240.-4490.*a),-38.+53.*a,19.+29.*a,489.-294.*a,59.);
    }
    Mouse=FVector2D(Width*(.402+.098*smooth(u(1140,1170))+.137*smooth(u(1250,1314))),Height*(.422+.078*smooth(u(1140,1170))-.154*smooth(u(1250,1326))));
    if(n==1175)click(.50,.497);
   }else{
    if(n==1464){SelectMode(2);Size=1;tap(EKeys::B);}
    if(n==1673&&Infinite)tap(EKeys::B);
    if(n==1710){Reset();SelectMode(0);}
    Mouse=FVector2D(Width*(.634-.126*smooth(u(1464,1581))+.111*smooth(u(1590,1672))),Height*(.512+.16*smooth(u(1491,1674))));
    if(f<1614){
     double a=u(1464,1614);view(W(332,26.,226),15.-32.*a,44.-12.*a,712.-113.*a,57.);
    }else if(f<1710){
     double a=u(1614,1710);view(W(333,14.,229),-24.-15.*a,37.+19.*a,560.+110.*a,57.);
    }else{
     double a=u(1710,1800);view(W(331,13.,225),-12.+8.*a,48.+5.*a,712.+49.*a,58.);
    }
   }
   if(n>=0&&n%24==0)UE_LOG(LogTemp,Display,TEXT("TOUR frame=%d view=%d xyz=%.0f,%.0f,%.0f climb=%d mantle=%d jump=%d"),n,int(View),Eye.X,Eye.Y,Eye.Z,int(WallClimbing),int(Mantling),int(!Grounded));
   break;
  }
  case 12:{
   Hidden=false;
   cut(501);cut(680);cut(878);
   if(f<501){
    double a=smooth(u(0,139)),b=smooth(u(127,411)),c=smooth(u(421,501));
    view(W(192,10.5-3.6*b,115),-18.+26.*a-24.*b+11.*c,21.-6.*a+12.*b+14.*c,120.-28.*a+7.*b+15.*c,58.);
   }else if(f<680){
    double a=u(501,680);view(W(332,38,226),-13.+20.*a,47.-15.*a,745.-177.*a,60.);
   }else if(f<878){
    double a=u(680,878);view(canopy()+V(0,0,5900.),-44.+44.*a,9.+14.*a,443.+144.*a,59.);
   }else{
    double a=smooth(u(878,1199));view(W(192,5.,115),24.-46.*a,38.-18.*a,103.-38.*a,58.);
   }
   if(n<940){
    double x=.384+.156*smooth(u(26,75))-.154*smooth(u(80,104))+.237*smooth(u(188,259))-.225*smooth(u(302,361))+.096*smooth(u(447,506));
    Mouse=FVector2D(Width*x,Height*(.477+.052*smooth(u(206,241))-.035*smooth(u(452,498))));
   }
   if(n==110||n==264||n==369){Key(EKeys::LeftMouseButton,IE_Pressed);Key(EKeys::LeftMouseButton,IE_Released);}
   if(n==213)SelectMode(1);if(n==470)SelectMode(2);if(n==877)SelectMode(0);
   if(n==478)Key(EKeys::Three,IE_Pressed);
   if(n==510)Key(EKeys::B,IE_Pressed);
   if(n==864&&Infinite)Key(EKeys::B,IE_Pressed);
   if(n==914)Key(EKeys::Two,IE_Pressed);
   if(n==940)findLoose(.49,.519);
   if(n==1135){Reset();if(PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();}
   break;
  }
 }
}
#include "Trial.inl"
