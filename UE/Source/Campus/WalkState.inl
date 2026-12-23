 // Each camera retains its own position. The orbit camera owns the saved
 // focus, distance and rotation, even when the other cameras are active.
 enum class EPerspective : uint8 { Orbit, First, Free };
 EPerspective View=EPerspective::Orbit,BeforeFlight=EPerspective::Orbit;
 bool OnFoot()const{return View==EPerspective::First;}
 bool Flying()const{return View==EPerspective::Free;}
 bool MouseLook()const{return View!=EPerspective::Orbit;}
 void SetPerspective(EPerspective next);
 void SetWalking(bool enabled){SetPerspective(enabled?EPerspective::First:EPerspective::Orbit);}
 void ToggleFlight(){SetPerspective(Flying()?BeforeFlight:EPerspective::Free);}
 bool WalkReady=false,WalkAim=false,WalkHeld=false,WalkFocus=true;
 bool WalkKeys[6]={},WalkTapped[4]={};
 bool WalkTest=false,MovementTest=false;
 double NextGroundCheck=0.,NextMissScan=0.;
 double WalkYaw=0.,WalkPitch=1.5,StrideAngle=0.,FootHeight=14.,FallVelocity=0.,
  StepMotion=0.,AimBlend=0.,WalkFired=-12.,GuideUntil=7.,ObserverFov=59.;
 V Walker=V::ZeroVector,MoveRate=V::ZeroVector,WalkCache=V::ZeroVector;
 FRotator WalkDirection=FRotator::ZeroRotator;
 struct FFootFace {V A,B,C,Normal;FBox Bounds;};
 TArray<FFootFace> WalkFaces;
 bool WalkDirty=true;
 Mesh* Launcher=nullptr;
 Mesh* Grips[2]={};
 double ClimbTravel=0.,GripDepth=52.;
 void MakeGrips();
 TArray<uint8> MotionAudio[5];
 double PaceDistance=0.,GripDistance=0.,AudioAt=-1.,AirAt=-1.;
 int FootstepIndex=0;
 void MotionSound(int id,double volume,double pitch=1.);
 void UpdateGrips(double dt);
 void HideGrips();
 void ViewFocus(bool focused);
 void BindPointer();
 void ParkControls();
 void TurnHead(double dx,double dy);
 bool WalkKey(FKey key,bool press);
 void WalkStep(double dt);
 void WalkHome();
 void LaunchRocket();
 void MakeLauncher();
 void UpdateLauncher(double dt);
 void CacheWalkFaces(const V& point);
 void EnsureFaces(const V& point);
 double WalkFloor(const V& point,double cap);
 bool WalkSupport(const V& point,double& surface,double step=42.);
 // Positive FallVelocity denotes downward motion, in Unreal units/second.
 bool Grounded=true,JumpHeld=false,WallClimbing=false,Mantling=false;
 double BufferedJump=-10.,PressedJump=-10.,GraceEnd=-10.,NextLedge=-10.;
 double SprintMix=0.,LandDip=0.,ClimbMix=0.,MantleTime=0.,MantleDuration=.46;
 V MantleFrom=V::ZeroVector,MantleTo=V::ZeroVector;
 void GroundReset();
 double WallGap=0.;
 bool HeadRoom(const V& feet);
 bool WallAhead(const V& feet,const V& dir);
 bool TryMantle(const V& dir);
 bool StepMantle(double dt);
 bool Traversing()const{return !Grounded||WallClimbing||Mantling;}
 bool FlightReady=false,FlyHeld[3]={},FlyTap[3]={},ZoomHeld=false;
 V FlightEye=V::ZeroVector,FlightRate=V::ZeroVector;
 double FlightYaw=0.,FlightPitch=-19.,FlightZoom=0.,FlightBoost=0.;
 int SpeedLevel=2;
 void FlightHome();
 void FlyStep(double dt);
 bool FlightKey(FKey key,bool press);
 void WalkTrial();
 void MovementTrial();
 void WalkHUD(ATableauHUD* hud,int width,int height);
 void Guide(ATableauHUD* hud,int width,int height);
