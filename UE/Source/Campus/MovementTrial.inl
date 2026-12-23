// Fixed-step functional tests use the normal control path and the cooked
// geometry. Test starting points are confined to this optional QA route.
void FTableau::MovementTrial(){
 static int passed=0,total=0;
 static V home,origin,other,freePose,walkPose,prior,climbBase;
 static double apex=0.,normal=0.,climbHeight=0.;
 static bool wall=false,ledge=false;
 auto expect=[&](bool valid,const TCHAR* test){
  total++;passed+=int(valid);
  const V p=OnFoot()?Walker:Eye;
  RecordQA(FString::Printf(TEXT("MOVE %s ok=%d p=(%.1f,%.1f,%.1f) v=%.1f ground=%d climb=%d mantle=%d shots=%d"),
   test,int(valid),p.X,p.Y,p.Z,Flying()?FlightRate.Size():MoveRate.Size(),int(Grounded),int(WallClimbing),int(Mantling),Shot));
 };
 auto down=[&](FKey k){Key(k,IE_Pressed);};
 auto up=[&](FKey k){Key(k,IE_Released);};
 auto tap=[&](FKey k){down(k);up(k);};
 auto button=[&](int id,int action=0){
  auto* btn=Buttons.FindByPredicate([&](const FMenuRect& r){return id==r.Key&&action==r.Action;});
  if(!btn)return false;
  Mouse=(btn->Low+btn->High)*.5;tap(EKeys::LeftMouseButton);return true;
 };
 auto place=[&](V p,double heading){
  ParkControls();GroundReset();Walker=p;
  Walker.Z=FootHeight=WalkFloor(p,p.Z+42.);
  WalkYaw=heading;WalkPitch=-4.;origin=Walker;climbHeight=0.;wall=ledge=false;
 };
 if(OnFoot()){
  wall|=WallClimbing;ledge|=Mantling;
  climbHeight=FMath::Max(climbHeight,Walker.Z-origin.Z);
  if(Frame>=412&&Frame<475)apex=FMath::Max(apex,Walker.Z-origin.Z);
 }
 if((Frame>=548&&Frame<=616&&Frame%6==0)||(Frame>=1140&&Frame%60==0)){
  RecordQA(FString::Printf(TEXT("PATH n=%d pos=(%.1f,%.1f,%.1f) g=%d c=%d m=%d vel=%.1f gap=%.1f ledge=%d"),Frame,Walker.X,Walker.Y,Walker.Z,int(Grounded),int(WallClimbing),int(Mantling),FallVelocity,WallGap,int(ledge)));
 }
 switch(Frame){
 case 5:home=Eye;expect(!MouseLook()&&PC->bShowMouseCursor&&Glyphs.Contains(TEXT("上帝视角")),TEXT("orbit"));break;
 case 9:expect(button(117)&&Flying()&&!PC->bShowMouseCursor,TEXT("flight_button"));break;
 case 13:expect(V::Dist(Eye,home)<.5,TEXT("takeoff_pose"));tap(EKeys::Home);break;
 case 21:origin=Eye;down(EKeys::W);break;
 case 71:expect(V::Dist(Eye,origin)>1050.&&Eye.Z<origin.Z-175.,TEXT("forward_inclined"));
  normal=FlightRate.Size();up(EKeys::W);down(EKeys::D);other=Eye;break;
 case 107:expect(Eye.Y>other.Y+490.,TEXT("strafe"));up(EKeys::D);down(EKeys::SpaceBar);other=Eye;break;
 case 146:expect(Eye.Z>other.Z+800.&&Shot==0,TEXT("ascend_without_shot"));up(EKeys::SpaceBar);other=Eye;
  down(EKeys::LeftControl);down(EKeys::RightShift);break;
 case 181:expect(Eye.Z<other.Z-1700.&&FlightRate.Size()>normal*2.,TEXT("descend_fast"));up(EKeys::LeftControl);up(EKeys::RightShift);
  for(int i=0;i<7;i++)tap(EKeys::MouseScrollUp);expect(SpeedLevel==4,TEXT("speed_cap"));down(EKeys::RightMouseButton);break;
 case 206:expect(Fov<42.,TEXT("flight_zoom"));up(EKeys::RightMouseButton);
  for(int i=0;i<8;i++)tap(EKeys::MouseScrollDown);expect(SpeedLevel==0,TEXT("precision"));break;
 case 219:{double h=FlightYaw;TurnHead(120.,130.);expect(FlightYaw>h+5.,TEXT("mouse_look"));break;}
 case 233:tap(EKeys::Tab);expect(Mode==1,TEXT("effects_available"));tap(EKeys::Q);down(EKeys::A);break;
 case 247:tap(EKeys::Escape);expect(Menu&&PC->bShowMouseCursor&&!WalkKeys[2],TEXT("release_mouse"));break;
 case 253:expect(button(103,3),TEXT("guide_tab"));break;
 case 265:expect(button(116,1)&&OnFoot()&&Menu&&PC->bShowMouseCursor,TEXT("choose_first"));break;
 case 274:expect(button(116,2)&&Flying()&&Menu&&!Launcher->IsVisible(),TEXT("choose_free"));break;
 case 298:expect(button(116,0)&&!MouseLook()&&Menu,TEXT("choose_orbit"));break;
 case 305:tap(EKeys::Escape);break;
 case 309:expect(V::Dist(home,Eye)<1.&&PC->bShowMouseCursor,TEXT("restore_orbit"));tap(EKeys::G);break;
 case 318:freePose=Eye;tap(EKeys::G);break;
 case 322:expect(!MouseLook()&&V::Dist(Eye,home)<1.,TEXT("toggle_back"));tap(EKeys::V);break;
 case 334:walkPose=Walker;tap(EKeys::G);break;
 case 347:expect(Flying()&&V::Dist(Eye,freePose)<2.,TEXT("remember_flight"));tap(EKeys::G);break;
 case 354:expect(OnFoot()&&Launcher->IsVisible()&&V::Dist(Walker,walkPose)<1.,TEXT("resume_walk"));down(EKeys::W);down(EKeys::LeftShift);break;
 case 393:expect(MoveRate.Size()>740.&&SprintMix>.80,TEXT("sprint"));up(EKeys::W);up(EKeys::LeftShift);break;
 case 412:origin=Walker;tap(EKeys::SpaceBar);break;
 case 430:expect(!Grounded&&Walker.Z>origin.Z+72.&&Shot==0,TEXT("jump_not_fire"));tap(EKeys::SpaceBar);break;
 case 468:expect(Grounded&&FMath::Abs(Walker.Z-origin.Z)<6.&&apex<106.,TEXT("land_no_double_jump"));break;
 case 480:place(W(424.,.3,355.19),0.);down(EKeys::SpaceBar);down(EKeys::W);break;
 case 510:up(EKeys::W);up(EKeys::SpaceBar);break;
 case 546:expect(Walker.X>origin.X+75.&&Walker.Z>origin.Z+64.&&Grounded,TEXT("steps_after_jump"));break;
 case 550:place(W(422.,.3,354.98),0.);down(EKeys::W);break;
 case 558:down(EKeys::SpaceBar);break;
 case 579:up(EKeys::W);break;
 case 616:up(EKeys::SpaceBar);expect(Walker.Z>origin.Z+65.&&Grounded,TEXT("platform"));expect(ledge,TEXT("pull_up"));break;
 case 620:{
  // Find a full-height facade from this model, then approach it from
  // a collision-free side. A rebuilding scene may have changed its bounds.
  bool found=false;
  for(int tag=1;tag<=44&&!found;tag++){
   const auto& box=Houses[tag].Bounds;
   if(!Structure(tag)||!box.IsValid||box.GetSize().Z<450.)continue;
   for(int step=1;step<20&&!found;step++){
    const double y=FMath::Lerp(box.Min.Y,box.Max.Y,step*.05);
    for(int off=-80;off<=560;off+=18){
     V p(box.Min.X+off,y,20.);double z=0.;
     if(!WalkSupport(p,z)||z>58.||!WallAhead(p,V::ForwardVector))continue;
     bool flat=true;
     for(int h=0;h<430&&flat;h+=45){
      V foot=p+V::UpVector*h;
      if(!WalkSupport(foot,z,5.)||!WallAhead(foot,V::ForwardVector))flat=false;
     }
     if(flat){found=true;place(p,0.);break;}
    }
   }
  }
  climbBase=Walker;expect(found,TEXT("real_wall"));down(EKeys::SpaceBar);break;
 }
 case 690:expect(Grips[0]&&Grips[0]->IsVisible()&&Grips[1]->IsVisible(),TEXT("alternating_grips"));break;
 case 693:expect(wall&&climbHeight>231.,TEXT("wall_climb"));up(EKeys::SpaceBar);break;
 case 756:expect(Grips[0]&&!Grips[0]->IsVisible()&&Launcher->IsVisible(),TEXT("release_grips"));expect(!WallClimbing&&Grounded&&Walker.Z<origin.Z+44.,TEXT("release_fall"));break;
 case 760:down(EKeys::SpaceBar);break;
 case 828:tap(EKeys::Escape);expect(!JumpHeld&&!WallClimbing&&PC->bShowMouseCursor,TEXT("pause_climb"));break;
 case 844:tap(EKeys::Escape);break;
 case 880:tap(EKeys::Home);tap(EKeys::G);tap(EKeys::Home);break;
 case 888:expect(Flying()&&!Grips[0]->IsVisible()&&!Launcher->IsVisible(),TEXT("no_props_in_free"));FlightEye.Z=FloorAt(FlightEye)+70.;down(EKeys::LeftControl);break;
 case 900:up(EKeys::LeftControl);expect(Eye.Z>=FloorAt(Eye)+60.9,TEXT("terrain_limit"));tap(EKeys::Home);break;
 case 904:FlightPitch=0.;FlightYaw=0.;SpeedLevel=4;down(EKeys::W);down(EKeys::LeftShift);prior=Eye;break;
 case 1111:expect(Eye.X>Houses[12].Bounds.Max.X&&Eye.X-prior.X>51000.,TEXT("cross_map"));up(EKeys::W);up(EKeys::LeftShift);tap(EKeys::Home);break;
 case 1120:tap(EKeys::G);tap(EKeys::Home);tap(EKeys::R);break;
 case 1130:expect(OnFoot()&&Grounded&&!WallClimbing&&!Mantling&&Shot==0,TEXT("clean_reset"));tap(EKeys::V);break;
 case 1135:expect(!MouseLook()&&PC->bShowMouseCursor&&V::Dist(Eye,home)<2.,TEXT("restore_final"));break;
 case 1140:tap(EKeys::V);place(climbBase,0.);down(EKeys::SpaceBar);break;
 case 1880:up(EKeys::SpaceBar);break;
 case 1970:
  expect(climbHeight>640.,TEXT("long_climb"));expect(ledge&&Grounded&&Walker.Z-origin.Z>440.,TEXT("upper_landing"));
  tap(EKeys::Home);tap(EKeys::V);break;
 case 1980:
  tap(EKeys::G);tap(EKeys::Home);
  break;
 case 1984:tap(EKeys::MouseScrollUp);expect(SpeedLevel==3,TEXT("wheel_speed"));tap(EKeys::LeftMouseButton);break;
 case 2016:expect(Flying()&&Shot==1&&Hits==1,TEXT("flight_pointer"));tap(EKeys::R);tap(EKeys::V);tap(EKeys::V);break;
 case 2020:tap(EKeys::Home);tap(EKeys::SpaceBar);break;
 case 2031:tap(EKeys::G);expect(Flying()&&!WallClimbing&&!JumpHeld&&!WalkHeld,TEXT("leave_in_air"));break;
 case 2041:tap(EKeys::G);break;
 case 2112:expect(OnFoot()&&Grounded&&Shot==0,TEXT("resume_land"));tap(EKeys::V);break;
 case 2120:{
  tap(EKeys::V);down(EKeys::W);down(EKeys::RightMouseButton);
  const bool active=OnFoot()&&WalkKeys[0]&&WalkAim;
  ViewFocus(false);
  expect(active&&!WalkFocus&&!WalkAim&&!WalkKeys[0]&&!WalkTapped[0],TEXT("focus_lost"));break;
 }
 case 2122:
  ViewFocus(true);
  expect(WalkFocus&&!PC->bShowMouseCursor&&!WalkHeld,TEXT("focus_recover"));tap(EKeys::V);break;
 case 2130:
  RecordQA(FString::Printf(TEXT("MOVEMENT_FINISHED %d / %d"),passed,total));
  FPlatformMisc::RequestExit(false);break;
 default:break;
 }
}
