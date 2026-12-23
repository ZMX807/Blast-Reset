// A free camera with independent position, velocity and field of view.
void FTableau::SetPerspective(EPerspective next){
 if(next==View||Series)return;
 const EPerspective old=View;
 if(old==EPerspective::Orbit)ObserverFov=Fov;
 if(next==EPerspective::Free)BeforeFlight=old;
 ParkControls();
 View=next;
 if(OnFoot()){
  if(!WalkReady)WalkHome();
  if(!Launcher)MakeLauncher();
  WalkDirty=true;
 }else if(Flying()){
  if(!FlightReady){
   // Start from the view the player has just composed, including its tilt.
   FlightEye=Eye;
   FRotator angles=old==EPerspective::First?WalkDirection:(Look-Eye).Rotation();
   FlightPitch=FMath::Clamp(angles.Pitch,-89.,89.);
   FlightYaw=angles.Yaw;FlightReady=true;
  }
 }else Fov=ObserverFov;
 if(Launcher)Launcher->SetVisibility(OnFoot());
 if(!OnFoot())HideGrips();
 GuideUntil=Time+6.;
 Buttons.Reset();if(!Menu)BindPointer();WakeInput();
 Camera(0.);
 if(PC&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
}
void FTableau::FlightHome(){
 const FBox& board=Houses[12].Bounds;
 const V focus=board.GetCenter()+V(0.,0.,680.);
 FlightEye=focus+V(-21600.,6100.,11200.);
 const auto rot=(focus-FlightEye).Rotation();
 FlightPitch=rot.Pitch;FlightYaw=rot.Yaw;
 FlightReady=true;SpeedLevel=2;ParkControls();
 if(PC&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
}
void FTableau::FlyStep(double dt){
 dt=FMath::Clamp(dt,0.,.085);
 auto axis=[&](int i){return double(WalkKeys[i]||WalkTapped[i]);};
 auto vertical=[&](int i){return FlyHeld[i]||FlyTap[i];};
 const double ahead=axis(0)-axis(1),side=axis(3)-axis(2);
 const double rise=double(vertical(0))-double(vertical(1)||vertical(2));
 if(dt>0.){
  for(bool& b:FlyTap)b=false;
  for(bool& b:WalkTapped)b=false;
 }
 const FRotator rotation(FlightPitch,FlightYaw,0.);
 const V movement=rotation.RotateVector(V(ahead,side,0.))+V::UpVector*rise;
 const bool fast=(WalkKeys[4]||WalkKeys[5])&&!movement.IsNearlyZero()&&!ZoomHeld;
 constexpr double rates[]={375.,900.,1980.,3730.,6350.};
 const double speed=rates[SpeedLevel]*(fast?2.8:ZoomHeld?.36:1.);
 // Integrate exponential damping analytically. Small taps work even if the
 // entire press occurred between two low-frame-rate updates.
 const V velocity=movement.GetSafeNormal()*speed;
 const double spring=movement.IsNearlyZero()?17.:11.;
 const double blend=1.-exp(-spring*dt);
 FlightEye+=velocity*dt+(FlightRate-velocity)*(blend/spring);
 FlightRate=FMath::Lerp(FlightRate,velocity,blend);
 if(FlightRate.SizeSquared()<.25)FlightRate=V::ZeroVector;
 const auto& board=Houses[12].Bounds;
 // Keep room for the full orbit view and approaches from outside the model.
 FlightEye.X=FMath::Clamp(FlightEye.X,board.Min.X-64000.,board.Max.X+64000.);
 FlightEye.Y=FMath::Clamp(FlightEye.Y,board.Min.Y-64000.,board.Max.Y+64000.);
 FlightEye.Z=FMath::Clamp(FlightEye.Z,FloorAt(FlightEye)+61.,110000.);
 if(fast&&FlightBoost<.12&&Time>AirAt){MotionSound(4,.13);AirAt=Time+1.16;}
 FlightZoom=FMath::Lerp(FlightZoom,double(ZoomHeld),1.-exp(-14.*dt));
 FlightBoost=FMath::Lerp(FlightBoost,double(fast),1.-exp(-7.*dt));
 if(!FlightRate.IsNearlyZero()||ZoomHeld)WakeInput();
 Eye=FlightEye;
 Fov=78.-39.*FlightZoom+(Opt.Shake?3.:0.)*FlightBoost;
 Cam->SetActorLocationAndRotation(Eye,rotation);
 Cam->GetCameraComponent()->SetFieldOfView(float(Fov));
 PC->SetViewTarget(Cam);
}
bool FTableau::FlightKey(FKey key,bool press){
 if(key==EKeys::SpaceBar||key==EKeys::LeftControl||key==EKeys::RightControl){
  const int k=key==EKeys::SpaceBar?0:key==EKeys::LeftControl?1:2;
  FlyHeld[k]=press;if(press)FlyTap[k]=true;
  return true;
 }
 if(key==EKeys::Home){if(press)FlightHome();return true;}
 if(key==EKeys::MouseScrollUp||key==EKeys::MouseScrollDown){
  if(press)SpeedLevel=FMath::Clamp(SpeedLevel+(key==EKeys::MouseScrollUp?1:-1),0,4);
  return true;
 }
 if(key==EKeys::RightMouseButton){ZoomHeld=press;return true;}
 if(key==EKeys::LeftMouseButton){
  if(press&&WalkFocus){
   FTarget spot;
   if(Mode==2||Ray(Eye,FRotator(FlightPitch,FlightYaw,0.).Vector(),spot))ClickAt(spot);
  }
  return true;
 }
 if(key==EKeys::F)return true;
 return false;
}
