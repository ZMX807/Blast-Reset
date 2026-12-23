// The walk camera tests just the current neighbourhood. Cut openings are
// reflected by the live triangles, even where Chaos has no static proxies.
void FTableau::ParkControls(){
 WalkHeld=WalkAim=Left=Right=Dragged=false;
 MoveRate=FlightRate=V::ZeroVector;
 for(bool& b:FlyHeld)b=false;
 for(bool& b:FlyTap)b=false;
 JumpHeld=WallClimbing=ZoomHeld=false;
 BufferedJump=PressedJump=-10.;
 SprintMix=ClimbMix=AimBlend=FlightBoost=FlightZoom=StepMotion=0.;
 PaceDistance=GripDistance=0.;
 for(bool& value:WalkKeys)value=false;
 for(bool& tap:WalkTapped)tap=false;
}
void FTableau::ViewFocus(bool focused){
 if(WalkFocus==focused)return;
 WalkFocus=focused;
 if(!focused){SwallowClick=false;ParkControls();}
 else if(MouseLook()&&!Menu)BindPointer();
}
void FTableau::BindPointer(){
 if(!PC||(!Playing&&!WalkTest))return;
 ParkControls();
 bool capture=MouseLook()&&!Menu&&WalkFocus;
 if(WalkTest){PC->SetShowMouseCursor(!capture);return;}
 if(capture){
  FInputModeGameOnly mode;
  mode.SetConsumeCaptureMouseDown(false);PC->SetInputMode(mode);
  PC->SetShowMouseCursor(false);
 }else{
  FInputModeGameAndUI mode;
  mode.SetHideCursorDuringCapture(false);
  mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
  PC->SetInputMode(mode);PC->SetShowMouseCursor(true);
  PC->CurrentMouseCursor=EMouseCursor::Default;
 }
 if(auto* vc=World->GetGameViewport()){
  vc->SetMouseCaptureMode(capture?EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown:EMouseCaptureMode::CaptureDuringMouseDown);
  vc->SetMouseLockMode(capture?EMouseLockMode::LockOnCapture:EMouseLockMode::DoNotLock);
 }
 if(!capture&&WalkFocus&&Width>0&&Height>0){
  Mouse=FVector2D(Width*.5,Height*.5);
  if(Playing)PC->SetMouseLocation(Width/2,Height/2);
 }
}
void FTableau::WalkHome(){
 Walker=W(413.,0.,371.);
 FootHeight=Walker.Z=FloorAt(Walker);
 WalkYaw=5.8;WalkPitch=3.75;StrideAngle=StepMotion=AimBlend=FallVelocity=0.;
 WalkReady=true;WalkDirty=true;WalkFired=-10.;GroundReset();
 ParkControls();
}
void FTableau::TurnHead(double dx,double dy){
 if(!MouseLook()||Menu||!WalkFocus)return;
 if(FMath::Abs(dx)+FMath::Abs(dy)<.0001)return;
 WakeInput();
 const double speed=.112*(.25+.15*Opt.MouseSpeed)*(1.-.54*(Flying()?FlightZoom:AimBlend));
 if(Flying()){
  FlightYaw=FMath::UnwindDegrees(FlightYaw+FMath::Clamp(dx,-1600.,1600.)*speed*(Opt.Invert?-1.:1.));
  FlightPitch=FMath::Clamp(FlightPitch+FMath::Clamp(dy,-1600.,1600.)*speed,-89.,89.);
  return;
 }
 WalkYaw=FMath::UnwindDegrees(WalkYaw+FMath::Clamp(dx,-1600.,1600.)*speed*(Opt.Invert?-1.:1.));
 WalkPitch=FMath::Clamp(WalkPitch+FMath::Clamp(dy,-1600.,1600.)*speed,-82.,84.);
}
void FTableau::CacheWalkFaces(const V& point){
 WalkCache=point;WalkDirty=false;WalkFaces.Reset();
 const FBox volume(point-V(670,670,920),point+V(670,670,636));
 for(auto& batch:Batches){
  if(!batch.FullBounds.IsValid||!volume.Intersect(batch.FullBounds))continue;
  // Decorative grass and tree leaves never block the observer.
  if(batch.Tag==12||batch.Tag==15||batch.Tag==16)continue;
  for(int k:batch.Members){
   auto& t=Tiles[k];if(!t.Bounds.IsValid||!volume.Intersect(t.Bounds))continue;
   auto& geo=t.Data;
   for(int j=0;j+2<geo.Ind.Num();j+=3){
    const V& a=geo.Pt[geo.Ind[j]];const V& b=geo.Pt[geo.Ind[j+1]];const V& c=geo.Pt[geo.Ind[j+2]];
    FBox bounds(a.ComponentMin(b).ComponentMin(c),a.ComponentMax(b).ComponentMax(c));
    if(!volume.Intersect(bounds)||bounds.GetExtent().GetMax()<1.6)continue;
    const V cross=(b-a).Cross(c-a);
    if(cross.SizeSquared()<.04)continue;
    WalkFaces.Add({a,b,c,cross.GetSafeNormal(),bounds});
   }
  }
 }
}
void FTableau::LaunchRocket(){
 if(!OnFoot()||Menu||Time-WalkFired<.60||!WalkFocus)return;
 FTarget spot;
 if(!Ray(Eye,WalkDirection.Vector(),spot)){NextMissScan=Time+.108;return;}
 NextMissScan=Time;
 spot.Handheld=true;
 spot.Wide=true;
 spot.Radius=Size==0?525.:Size==1?828.:1110.;
 WalkFired=Time;
 Fire(spot);
}
bool FTableau::WalkKey(FKey key,bool press){
 if(!MouseLook()||Menu)return false;
 const FKey keys[]={EKeys::W,EKeys::S,EKeys::A,EKeys::D,EKeys::LeftShift,EKeys::RightShift};
 for(int i=0;i<6;i++)if(key==keys[i]){
  WalkKeys[i]=press;
  if(i<4&&press)WalkTapped[i]=true;
  return true;
 }
 if(Flying())return FlightKey(key,press);
 if(key==EKeys::SpaceBar){
  if(press&&!JumpHeld){BufferedJump=Time+.13;PressedJump=Time;}
  JumpHeld=press;
  return true;
 }
 if(key==EKeys::LeftMouseButton){
  WalkHeld=press;if(press){NextMissScan=Time;LaunchRocket();}return true;
 }
 if(key==EKeys::RightMouseButton){WalkAim=press;return true;}
 if(key==EKeys::Home){if(press)WalkHome();return true;}
 if(key==EKeys::Tab||key==EKeys::Q||key==EKeys::MouseScrollUp||key==EKeys::MouseScrollDown||key==EKeys::F){
  if(press&&key!=EKeys::F)Size=(Size+(key==EKeys::Tab||key==EKeys::MouseScrollUp?1:2))%3;
  return true;
 }
 return false;
}
