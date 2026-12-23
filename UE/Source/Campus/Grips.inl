// A pair of lightweight, independently animated gloves. Finger lengths,
// knuckles and a continuous tapered cuff are authored in local hand space.
void FTableau::MakeGrips(){
 if(Grips[0])return;
 const C sleeve(.068f,.179f,.192f),palm(.05f,.074f,.08f),joint(.010f,.017f,.021f),
  accent(.94f,.30f,.049f),seam(.54f,.54f,.39f),pad(.086f,.158f,.157f),tab(.157f,.80f,.62f);
 for(int hand=0;hand<2;hand++){
  const double side=hand?1.:-1.;
  FSurface g;
  auto face=[&](V a,V b,V c,V n,C color){
   if((c-a).Cross(b-a).Dot(n)<0.)Swap(b,c);
   n.Normalize();color.A=1.f;
   g.Tri({a,n,color},{b,n,color},{c,n,color});
  };
  // Join two elliptical cross-sections, allowing a bent centreline.
  auto loft=[&](V a,V b,double ax,double ay,double bx,double by,C color,int seg=12){
   for(int j=0;j<seg;j++){
    const double t=2.*PI*j/seg,u=2.*PI*(j+1)/seg;
    auto ring=[&](V center,double x,double y,double angle){return center+V(x*cos(angle),side*y*sin(angle),0.);};
    const V p=ring(a,ax,ay,t),q=ring(a,ax,ay,u),r=ring(b,bx,by,u),s=ring(b,bx,by,t);
    V n=(q-p).Cross(s-p);
    if(n.Dot(p-a)<0.)n=-n;
    face(p,q,r,n,color);face(r,s,p,n,color);
    face(a,p,q,-V::UpVector,color*.85f);face(b,s,r,V::UpVector,color);
   }
  };
  auto cover=[&](V center,double x,double y,double h,C color,int seg=12){
   V low=center-V::UpVector*h,high=center+V::UpVector*h;
   loft(low,low+V::UpVector*(h*.43),x*.56,y*.72,x,y,color,seg);
   loft(low+V::UpVector*(h*.43),high-V::UpVector*(h*.43),x,y,x,y,color,seg);
   loft(high-V::UpVector*(h*.43),high,x,y,x*.60,y*.76,color,seg);
  };
  loft(V(-12.,side*22.,-77.),V(-10.,side*7.5,-34.),8.,8.6,6.6,7.3,sleeve);
  // Adjacent bands share the exact same rings as the sleeve.
  // Offset decals would detach when viewed at an oblique angle.
  V seamStart(-10.,side*7.5,-34.);
  double sx=6.6,sy=7.3;
  auto cuff=[&](double z,double raised,C color){
   double t=(z+34.)/21.8;
   V end(-10.+5.5*t,side*(7.5-6.5*t),z);
   double x=6.6-2.1*t+raised,y=7.3-2.*t+raised;
   loft(seamStart,end,sx,sy,x,y,color);
   sx=x;sy=y;seamStart=end;
  };
  cuff(-18.8,0.,sleeve);
  cuff(-18.35,.11,pad);cuff(-17.8,0.,pad);
  cuff(-17.2,.11,sleeve);cuff(-16.7,0.,pad);
  cuff(-16.35,.09,sleeve);cuff(-15.6,.08,accent);
  cuff(-15.44,0.,pad);cuff(-12.2,0.,sleeve);
  loft(V(-4.5,side,-12.2),V(-3.35,.64*side,-10.6),4.5,5.3,4.46,5.42,joint);
  loft(V(-3.35,.64*side,-10.6),V(-2.25,.2*side,-8.2),4.46,5.42,4.14,4.94,accent);
  loft(V(-2.25,.2*side,-8.2),V(-.62,0.,-4.7),4.14,4.94,3.17,4.75,palm);
  loft(V(-.77,0.,-5.4),V(0.,0.,2.93),2.77,4.27,1.92,4.69,palm);
  cover(V(-2.11,side*.24,-1.62),.80,3.70,2.72,pad);
  cover(V(-2.96,side*.1,-1.51),.15,1.85,.61,joint);
  cover(V(-3.11,side*.1,-1.51),.09,1.05,.21,tab);
  const double sizes[]={6.84,7.58,7.02,5.35};
  for(int finger=0;finger<4;finger++){
   const double y=(finger-1.5)*2.18,z=finger==3?2.06:2.8;
   const double h=sizes[finger],r=1.02-finger*.034;
   V root(-.08,side*y,z),middle(.31,side*y*1.14,z+h*.52),end(1.10,side*y*1.29,z+h);
   loft(root,middle,1.28,r,1.1,r*.91,palm,9);
   cover(root+V(-.81,0.,.25),.72,r*1.03,1.13,pad,9);
   cover(middle,1.105,r*.94,.56,joint,9);
   loft(middle,end,1.034,r*.904,.72,r*.77,finger==0?pad:palm,9);
   cover(end, .738,r*.80,.68,palm,9);
   if(finger!=3)cover(middle+V(-1.06,0.,.89),.107,r*.77,.23,finger==0?accent:seam,8);
  }
  const V thumb(-.18,-side*3.64,-3.67),knuckle(.92,-side*5.9,-1.27),tip(1.54,-side*7.09,1.74);
  loft(thumb,knuckle,2.04,1.85,1.60,1.54,palm,11);
  cover(knuckle,1.62,1.53,1.12,pad,11);
  loft(knuckle,tip,1.43,1.37,1.08,1.05,palm,11);
  cover(tip,1.08,1.03,.84,palm,10);
  auto* mesh=NewMesh(Stone,nullptr,true);
  mesh->SetCastShadow(false);mesh->SetReceivesDecals(false);mesh->SetVisibleInRayTracing(false);
  mesh->bUseAsOccluder=false;mesh->SetVisibility(false);
  UploadSurface(mesh,g);Grips[hand]=mesh;
 }
}
void FTableau::HideGrips(){
 for(auto* grip:Grips)if(grip&&grip->IsVisible())grip->SetVisibility(false);
}
void FTableau::UpdateGrips(double dt){
 if(ClimbMix<.036||WalkHeld||WalkAim){HideGrips();return;}
 MakeGrips();
 // Drive the two alternating reach cycles from the vertical travel of the
 // body. During the planted phase the hand stays at the same world height.
 const double u=Mantling?sat(MantleTime/MantleDuration):0.;
 const double clearance=FMath::Clamp(WallGap-7.,35.,52.);
 GripDepth=FMath::Lerp(GripDepth,clearance,1.-exp(-dt*22.));
 const double depth=FMath::Min(GripDepth,clearance);
 const FQuat heading=FRotator(0.,WalkYaw,0.).Quaternion();
 for(int i=0;i<2;i++){
  const double sign=i?1.:-1.;
  const double phase=FMath::Fmod(ClimbTravel/116.+i*.5,1.);
  const double swing=sat((phase-.49)/.51),flex=sin(swing*PI);
  double z=10.-116.*phase+116.*smooth(swing);
  double x=depth-9.*flex;
  if(Mantling){
   const double lift=smooth(u*4.);
   x=FMath::Lerp(x,FMath::Min(49.,V::Dist2D(Walker,MantleTo)-5.),lift);
   z=FMath::Lerp(z,FMath::Clamp(MantleTo.Z-Eye.Z-3.,-46.,14.)+sign*3.,lift);
  }
  z-=(1.-smooth(ClimbMix))*49.;
  // Keep a projection margin in front of window frames. The same
  // uniform scale is applied to position and model to preserve angular size.
  const double projection=FMath::Clamp(30./depth,.58,.87);
  const V placement(x,sign*(x*.406+2.4*flex),z);

  const FQuat twist=FRotator(-flex*9.,sign*(4.5+4.*flex),sign*(11.+flex*6.)).Quaternion();
  auto* grip=Grips[i];
  grip->SetWorldTransform(FTransform(heading*twist,Eye+heading.RotateVector(placement*projection),V(projection)));
  if(!grip->IsVisible())grip->SetVisibility(true);
 }
}
