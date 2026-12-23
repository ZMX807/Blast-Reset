// A fictional, oversized enamel prop for the miniature. Built once in
// camera-local space, with an open silhouette, ceramic bands and a light strip.
void FTableau::MakeLauncher(){
 FSurface shell;
 const C enamel(.072f,.161f,.176f),night(.017f,.032f,.039f),edge(.18f,.29f,.295f),cream(.88f,.79f,.605f),
   amber(1.f,.314f,.047f),rubber(.026f,.045f,.051f),lamp(.23f,1.f,.71f),rim(.42f,.48f,.44f);
 auto tri=[&](V a,V b,V c,V normal,C shade){
  if((c-a).Cross(b-a).Dot(normal)<0.)Swap(b,c);
  V n=normal.GetSafeNormal();shade.A=1.f;
  shell.Tri({a,n,shade},{b,n,shade},{c,n,shade});
 };
 auto face=[&](V a,V b,V c,V d,V normal,C shade){tri(a,b,c,normal,shade);tri(c,d,a,normal,shade);};
 auto band=[&](double x,double end,double r,double finish,C shade,V shift=V::ZeroVector,int seg=28){
  for(int i=0;i<seg;i++){
   double a=i*2.*PI/seg,b=(i+1)*2.*PI/seg;
   V u(0.,cos(a),sin(a)),v(0.,cos(b),sin(b));
   V low=shift+V(x,0,0),high=shift+V(end,0,0);
   V one=low+u*r,two=low+v*r,three=high+v*finish,four=high+u*finish;
   V norm=(u+v)*.5+V((r-finish)/(end-x),0,0);
   face(one,two,three,four,norm,shade);
   tri(one,two,low,-V::ForwardVector,shade*.73f);
   tri(three,four,high,V::ForwardVector,shade*.89f);
  }
 };
 auto block=[&](V center,V extent,C shade){
  for(int j=0;j<3;j++)for(int sign:{-1,1}){
   V n=V::ZeroVector;n[j]=sign;
   V u=V::ZeroVector,v=V::ZeroVector;
   u[(j+1)%3]=extent[(j+1)%3];v[(j+2)%3]=extent[(j+2)%3];
   V plane=center+extent*n;
   face(plane-u-v,plane+u-v,plane+u+v,plane-u+v,n,shade);
  }
 };
 band(4,79,7.84,7.1,enamel);
 band(7,18,8.85,8.85,rubber);
 band(17,22,9.1,9.05,amber);
 band(21.8,25,9.17,8.6,night);
 band(25,40,8.55,8.03,cream);
 band(26,26.7,8.68,8.68,amber);
 band(38,40,8.52,8.47,amber);
 for(int j=0;j<6;++j)band(41.1+j*1.68,42.22+j*1.68,8.46,8.24,rubber);
 band(51,54,8.7,8.38,edge);
 band(54,68,7.97,7.81,enamel);
 band(68,75,8.18,9.84,cream);
 band(73,75,9.61,9.97,amber);
 band(75,82,10.,10.,night);
 band(76,78,10.11,10.11,rim);
 band(80.4,81.7,10.15,10.15,amber);
 block(V(56,-4.6,6.78),V(14,2.8,1.18),edge);
 block(V(56,-4.6,7.98),V(13.8,2.77,.45),night);
 for(int j=0;j<7;j++)block(V(45.5+j*3.47,-4.6,8.55),V(1.08,1.49,.19),j<5?lamp:amber);
 for(int j=0;j<5;j++)block(V(55.+j*2.7,-7.78,1.1),V(.73,.37,2.02),night);
 for(int j=0;j<2;++j){
  double z=1.+j*2.15;
  block(V(33,-8.27,z),V(3.23,.47,.6),j==0?amber:enamel);
 }
 block(V(62,.44,8.35),V(4.1,3.,.87),night);
 for(int s:{-1,1})block(V(62,.44+s*2.7,11.5),V(1.02,.37,2.63),enamel);
 block(V(62,.44,14.1),V(1.08,3.01,.32),edge);
 block(V(61,.44,10.18),V(.22,.26,1.12),amber);
 band(24.8,37,1.55,1.26,edge,V(0.,4.2,7.52),14);
 band(23.4,24.8,1.46,1.45,lamp,V(0.,4.2,7.52),14);
 Launcher=NewMesh(Stone,nullptr,true);
 Launcher->SetCastShadow(false);Launcher->SetReceivesDecals(false);
 Launcher->SetVisibleInRayTracing(false);Launcher->bUseAsOccluder=false;
 UploadSurface(Launcher,shell,V::ZeroVector,0);
}
void FTableau::UpdateLauncher(double dt){
 if(!Launcher)return;
 UpdateGrips(dt);
 const bool show=ClimbMix<.55||WalkAim||WalkHeld;
 if(show!=Launcher->IsVisible())Launcher->SetVisibility(show);
 if(!show)return;
 double age=FMath::Max(0.,Time-WalkFired),recoil=exp(-age*8.8)*sin(FMath::Min(PI,age*17.));
 double strength=Opt.Shake==0?0.:Opt.Shake==1?.52:1.;
 double k=StepMotion*(1.-AimBlend)*strength;
 V offset(-3.-recoil*5.,25.-AimBlend*9.8+sin(StrideAngle)*.88*k,
          -23.3+AimBlend*5.25-recoil*1.75+cos(StrideAngle*2.)*.58*k);
 FRotator relative(3.7+recoil*5.*strength,-8.2+AimBlend*2.4,-3.2+3.2*AimBlend);
 const double dip=ClimbMix*.9+SprintMix*.38;
 offset.Z-=dip*9.8;offset.Y+=dip*2.2;
 relative.Pitch-=16.*dip;
 relative.Roll-=9.*dip;
 FQuat look=WalkDirection.Quaternion();
 Launcher->SetWorldLocationAndRotation(Eye+look.RotateVector(offset),look*relative.Quaternion());
}
