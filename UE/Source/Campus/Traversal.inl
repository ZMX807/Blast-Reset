// The visual geometry, crater mesh and settled debris are the source of
// truth for walking. No authored trigger volumes or fixed climbing routes.
void FTableau::MotionSound(int id,double volume,double pitch){
 if(Menu||!WalkFocus||Time<AudioAt)return;
 if(DualFilm)UE_LOG(LogTemp,Display,TEXT("MOVE_AUDIO frame=%d cue=%d gain=%.3f pitch=%.3f"),Frame-48,id,volume,pitch);
 if(Playing&&Volume>.001f)Sound(MotionAudio[id],volume,pitch);
 AudioAt=Time+.085;
}
void FTableau::GroundReset(){
 Grounded=true;JumpHeld=Mantling=WallClimbing=false;
 FallVelocity=LandDip=ClimbMix=SprintMix=MantleTime=ClimbTravel=0.;
 BufferedJump=PressedJump=NextLedge=GraceEnd=-10.;
 NextGroundCheck=0.;WalkDirty=true;
}
void FTableau::EnsureFaces(const V& point){
 if(WalkDirty||V::DistSquaredXY(point,WalkCache)>468.*468.||FMath::Abs(point.Z-WalkCache.Z)>283.)
  CacheWalkFaces(point);
}
double FTableau::WalkFloor(const V& point,double cap){
 EnsureFaces(point);
 double z=FloorAt(point);
 for(const auto& t:WalkFaces){
  if(t.Bounds.Max.Z<=z||t.Bounds.Min.Z>cap||FMath::Abs(t.Normal.Z)<.64||!t.Bounds.IsInsideOrOnXY(point))continue;
  double level=t.A.Z-((point.X-t.A.X)*t.Normal.X+(point.Y-t.A.Y)*t.Normal.Y)/t.Normal.Z;
  if(level<=z||level>cap)continue;
  const V p(point.X,point.Y,level);
  if(V::DistSquared(p,FMath::ClosestPointOnTriangleToPoint(p,t.A,t.B,t.C))<.12)z=level;
 }
 for(const auto& entry:Piles){
  const auto& group=entry.Value;
  if(!group.WorldBox.IsInsideOrOnXY(point)||group.WorldBox.Max.Z<=z)continue;
  for(int id:group.Keys){
   const auto& box=Stock[id].WorldBox;
   if(box.Max.Z>z&&box.Max.Z<=cap&&box.IsInsideOrOnXY(point))z=box.Max.Z;
  }
 }
 return z;
}
bool FTableau::WalkSupport(const V& point,double& surface,double step){
 // Test the proposed position, including head clearance when going up.
 // Airborne movement deliberately has almost no step-up allowance.
 surface=WalkFloor(point,point.Z+step);
 if(surface>point.Z+step+.5)return false;
 constexpr double radius=23.,height=181.;
 const double bottom=FMath::Max(point.Z,surface);
 const double lip=FMath::Max(point.Z+step,bottom+2.);
 const FBox bounds(V(point.X-radius,point.Y-radius,lip),V(point.X+radius,point.Y+radius,bottom+height));
 for(const auto& t:WalkFaces){
  if(!bounds.Intersect(t.Bounds)||t.Bounds.Max.Z<lip+.01)continue;
  for(double h:{24.,57.,90.,123.,154.,158.}){
   const double z=bottom+h;
   if(z+radius<t.Bounds.Min.Z||z-radius>t.Bounds.Max.Z||z+radius<lip)continue;
   const V center(point.X,point.Y,z);
   const V closest=FMath::ClosestPointOnTriangleToPoint(center,t.A,t.B,t.C);
   if(closest.Z>lip&&V::DistSquared(closest,center)<radius*radius)return false;
  }
 }
 for(const auto& entry:Piles){
  const auto& group=entry.Value;
  if(!group.WorldBox.Intersect(bounds))continue;
  for(int id:group.Keys){
   const FBox& b=Stock[id].WorldBox;
   if(b.Max.Z<=lip||!b.Intersect(bounds)||b.GetExtent().GetMax()<16.)continue;
   if(b.ComputeSquaredDistanceToPoint(V(point.X,point.Y,FMath::Clamp(bottom+90.,b.Min.Z,b.Max.Z)))<radius*radius)return false;
  }
 }
 return true;
}
// Only the head sweeps into new space on a vertical ascent. A low step
// already touching our feet must never block a jump or the start of a vault.
bool FTableau::HeadRoom(const V& feet){
 EnsureFaces(feet);
 const V head=feet+V::UpVector*158.;
 const V r(23.);
 const FBox query(head-r,head+r);
 for(const auto& f:WalkFaces){
  if(!query.Intersect(f.Bounds))continue;
  const V nearPoint=FMath::ClosestPointOnTriangleToPoint(head,f.A,f.B,f.C);
  if(nearPoint.Z>head.Z-5.&&V::DistSquared(head,nearPoint)<r.X*r.X)return false;
 }
 for(auto& entry:Piles){
  auto& group=entry.Value;if(!group.WorldBox.Intersect(query))continue;
  for(int id:group.Keys){
   const auto& box=Stock[id].WorldBox;
   if(box.Max.Z>=head.Z-5.&&box.ComputeSquaredDistanceToPoint(head)<r.X*r.X&&box.GetExtent().GetMax()>=16.)return false;
  }
 }
 return true;
}
bool FTableau::WallAhead(const V& feet,const V& dir){
 WallGap=102.;
 EnsureFaces(feet);
 const FBox zone(feet-V(94.,94.,2.),feet+V(94.,94.,176.));
 for(const auto& t:WalkFaces){
  if(!t.Bounds.Intersect(zone)||FMath::Abs(t.Normal.Z)>.55)continue;
  double dot=V::DotProduct(t.Normal,dir);
  if(FMath::Abs(dot)<.59)continue;
  for(double h:{48.,96.,148.,18.}){
   const V base=feet+V::UpVector*h;
   if(t.Bounds.Min.Z>base.Z||t.Bounds.Max.Z<base.Z)continue;
   double d=V::DotProduct(t.A-base,t.Normal)/dot;
   if(d<3.||d>92.||d>=WallGap)continue;
   const V p=base+dir*d;
   if(V::DistSquared(p,FMath::ClosestPointOnTriangleToPoint(p,t.A,t.B,t.C))<1.)WallGap=d;
  }
 }
 for(auto& row:Piles){
  if(!row.Value.WorldBox.Intersect(zone))continue;
  for(int id:row.Value.Keys){
   const auto& box=Stock[id].WorldBox;
   if(box.Max.Z<feet.Z+30.||box.Min.Z>feet.Z+144.||box.GetExtent().GetMax()<24.)continue;
   const V center(feet.X,feet.Y,FMath::Clamp(feet.Z+86.,box.Min.Z,box.Max.Z));
   if(FMath::LineBoxIntersection(box,center,center+dir*72.,dir*72.))
    WallGap=FMath::Min(WallGap,(box.GetClosestPointTo(center)-center).Size());
  }
 }
 return WallGap<=92.;
}
bool FTableau::TryMantle(const V& dir){
 if(Time<NextLedge)return false;
 NextLedge=Time+.067;
 const auto& board=Houses[12].Bounds;
 // Reject a ledge with no room to stand on top. The pull-up must be
 // clear over the lip too, even if a usable floor exists behind it.
 for(double reach:{48.,67.,86.,105.,124.,143.,162.}){
  V end=Walker+dir*reach;
  if(!board.IsInsideXY(end))continue;
  end.Z=WalkFloor(end,Walker.Z+184.);
  double rise=end.Z-Walker.Z;
  if(rise<10.||rise>184.)continue;
  double ground=0.;
  if(!WalkSupport(end,ground,5.)||FMath::Abs(ground-end.Z)>4.)continue;
  bool clear=true;
  for(double up=15.;up<rise+16.;up+=15.){
   if(!HeadRoom(Walker+V::UpVector*up)){clear=false;break;}
  }
  if(!clear)continue;
  for(double d=0.;d<reach;d+=15.){
   V p=Walker+dir*d;p.Z=end.Z+9.;
   if(!WalkSupport(p,ground,6.)){clear=false;break;}
  }
  if(!clear)continue;
  MotionSound(3,.29,.88);
  MantleFrom=Walker;MantleTo=end;MantleTime=0.;
  MantleDuration=FMath::Clamp(.27+rise*.00142+reach*.0006,.31,.64);
  FallVelocity=0.;MoveRate=V::ZeroVector;
  Grounded=WallClimbing=false;Mantling=true;BufferedJump=GraceEnd=-10.;
  return true;
 }
 return false;
}
bool FTableau::StepMantle(double dt){
 if(!Mantling)return false;
 MantleTime+=dt;
 const double u=sat(MantleTime/MantleDuration);
 double top=WalkFloor(MantleTo,MantleTo.Z+5.);
 V next=FMath::Lerp(MantleFrom,MantleTo,smooth((u-.52)/.48));
 next.Z=FMath::Lerp(MantleFrom.Z,MantleTo.Z+10.,smooth(u/.54))-10.*smooth((u-.76)/.24);
 double under=0.;
 // Destruction may invalidate a handhold during this very animation.
 if(FMath::Abs(top-MantleTo.Z)>7.||!(u<.52?HeadRoom(next):WalkSupport(next,under,6.))){
  Mantling=WallClimbing=Grounded=false;
  FallVelocity=0.;NextLedge=Time+.18;return false;
 }
 Walker=next;FootHeight=Walker.Z;
 if(u>=1.){
  Walker.Z=FootHeight=top;Mantling=false;Grounded=true;GraceEnd=Time+.085;
  NextLedge=Time+.12;LandDip=2.8;MotionSound(0,.24,.88);
 }
 return true;
}
void FTableau::WalkStep(double dt){
 dt=FMath::Min(.085,dt);
 if(dt<=0.)return;
 auto axis=[&](int i){return double(WalkKeys[i]||WalkTapped[i]);};
 const double fwd=axis(0)-axis(1),side=axis(3)-axis(2);
 for(bool& tap:WalkTapped)tap=false;
 const bool running=(WalkKeys[4]||WalkKeys[5])&&!WalkAim&&(fwd||side);
 const FRotator facing(0.,WalkYaw,0.);
 const V front=facing.Vector();
 const auto& board=Houses[12].Bounds;
 AimBlend=FMath::Lerp(AimBlend,double(WalkAim&&!Mantling&&!WallClimbing),1.-exp(-dt*15.));
 SprintMix=FMath::Lerp(SprintMix,double(running&&Grounded&&MoveRate.SizeSquared()>360.*360.),1.-exp(-dt*9.));
 ClimbMix=FMath::Lerp(ClimbMix,double(WallClimbing||Mantling),1.-exp(-dt*11.));
 LandDip*=exp(-dt*14.);
 if(Mantling&&StepMantle(dt)){WakeInput();return;}
 if(Grounded)GraceEnd=Time+.09;
 if(BufferedJump>=Time&&GraceEnd>=Time){
  MotionSound(0,.22,1.21);PaceDistance=0.;
  FallVelocity=-530.;Grounded=false;GraceEnd=BufferedJump=-10.;
 }
 const bool seek=JumpHeld&&Time-PressedJump>.095&&fwd>=0.&&WalkFocus;
 WallClimbing=seek&&WallAhead(Walker,front);
 if(WallClimbing){
  WakeInput();
  if(TryMantle(front)&&StepMantle(dt))return;
  Grounded=false;FallVelocity=-259.;GraceEnd=-10.;
 }
 V want=facing.RotateVector(V(fwd,side,0.).GetSafeNormal())*(WalkAim?218.:running?776.:378.);
 if(WallClimbing){
  // Leave room around the camera for the relief of window surrounds.
  want=facing.RotateVector(V(FMath::Clamp((WallGap-58.)*8.,-244.,212.),side*139.,0.));
 }
 const double traction=WallClimbing?27.:Grounded?17.:6.;
 MoveRate=FMath::Lerp(MoveRate,want,1.-exp(-dt*traction));
 if(MoveRate.SizeSquared()<.1)MoveRate=V::ZeroVector;
 if(MoveRate.IsNearlyZero()&&Grounded&&!JumpHeld&&!WalkDirty&&BusyCount==0&&
    FMath::Abs(Walker.Z-FootHeight)<.02&&Time<NextGroundCheck){
  StepMotion*=exp(-dt*13.);if(WalkHeld)WakeInput();return;
 }
 NextGroundCheck=Time+.091;
 const V before=Walker;
 const int steps=FMath::Max(1,FMath::CeilToInt32(FMath::Max(MoveRate.Size(),FMath::Abs(FallVelocity)+dt*1420.)*dt/11.));
 const double slice=dt/steps;
 auto move=[&](V delta){
  V p=Walker+delta;
  p.X=FMath::Clamp(p.X,board.Min.X+69.,board.Max.X-69.);
  p.Y=FMath::Clamp(p.Y,board.Min.Y+69.,board.Max.Y-69.);
  double z=0.;
  if(!WalkSupport(p,z,Grounded?42.:4.))return false;
  Walker=p;
  if(z>Walker.Z)Walker.Z=z;
  return true;
 };
 for(int j=0;j<steps;j++){
  const V delta=MoveRate*slice;
  if(!delta.IsNearlyZero()&&!move(delta)){
   if(FMath::Abs(delta.X)>.001)move(V(delta.X,0,0));
   if(FMath::Abs(delta.Y)>.001)move(V(0,delta.Y,0));
  }
  double z=WalkFloor(Walker,Walker.Z+(Grounded?42.:4.));
  if(Grounded&&Walker.Z<=z+2.){
   Walker.Z=z;FallVelocity=0.;continue;
  }
  Grounded=false;
  if(!WallClimbing)FallVelocity=FMath::Min(1530.,FallVelocity+slice*1420.);
  if(FallVelocity<0.){
   V up=Walker-V::UpVector*(FallVelocity*slice);
   if(HeadRoom(up))Walker=up;
   else if(WallClimbing){
    // Find free space outside shallow projections. Never move through
    // the ceiling of a passage or through full-depth geometry.
    bool clear=false;
    for(double d=4.;d<=46.&&d+WallGap<91.;d+=4.){
     double below=0.;
     V out=Walker-front*d;
     if(!WalkSupport(out,below,5.))break;
     if(HeadRoom(up-front*d)){Walker=up-front*d;clear=true;break;}
    }
    if(!clear){FallVelocity=0.;WallClimbing=false;}
   }else FallVelocity=0.;
  }else{
   Walker.Z-=FallVelocity*slice;
   if(Walker.Z<=z){
    if(FallVelocity>338.){MotionSound(2,FMath::Min(.52,.20+FallVelocity*.00029),.98);PaceDistance=0.;}
    Walker.Z=z;LandDip=FMath::Clamp((FallVelocity-273.)*.023,0.,8.);
    Grounded=true;FallVelocity=0.;
   }
  }
 }
 if(WallClimbing){
  const double rise=FMath::Max(0.,Walker.Z-before.Z);
  ClimbTravel+=rise;GripDistance+=rise;
  if(GripDistance>=58.){
   GripDistance=FMath::Fmod(GripDistance,58.);
   MotionSound(3,.21,(int(ClimbTravel/58.)%2)?.91:1.07);
  }
 }
 const double above=Grounded?26.:8.;
 FootHeight=FMath::Clamp(FMath::Lerp(FootHeight,Walker.Z,1.-exp(-dt*(Grounded?19.:39.))),Walker.Z-above,Walker.Z+8.);
 const double moved=V::Dist2D(Walker,before);
 if(Grounded&&moved>.03){
  PaceDistance+=moved;double stride=140.+SprintMix*54.;
  if(PaceDistance>=stride){
   PaceDistance=FMath::Fmod(PaceDistance,stride);
   MotionSound((FootstepIndex++)&1,.176+.105*SprintMix,1.-.068*SprintMix+.026*cos(StrideAngle));
  }
 }
 StrideAngle=FMath::Fmod(StrideAngle+moved*.037,2.*PI);
 StepMotion=FMath::Lerp(StepMotion,Grounded?sat(moved/FMath::Max(.001,dt*373.)):0.,1.-exp(-dt*13.));
 if(moved>.1||WalkHeld||Traversing())WakeInput();
}
