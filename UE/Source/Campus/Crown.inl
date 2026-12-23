// A reusable family of billboard wisps surrounds a three-dimensional torus.
// All timings, colors and motion are deliberately stylized for a tabletop scene.
void FTableau::MakeStorm(){
 auto& sky=SkyBurst;SetupSheet(sky.Sheets,true);FRandomStream s(38801);
 auto vol=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Look/M_Roll.M_Roll"));
 auto flame=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Look/M_Blaze.M_Blaze"));
 auto veil=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Look/M_Dust.M_Dust"));
 auto light=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Look/M_Light.M_Light"));
 auto actor=World->SpawnActor<APointLight>();sky.Light=actor->PointLightComponent;
 sky.Light->SetMobility(EComponentMobility::Movable);sky.Light->SetCastShadows(false);sky.Light->SetIntensity(0);
 sky.Light->SetLightColor(C(1.f,.418f,.135f));sky.Light->SetAttenuationRadius(18100.);
 const int counts[]={4,27,28,42,31,30,12,74,24};
 for(int k=0;k<9;k++)for(int j=0;j<counts[k];j++){
  int group=(k==0||k==6)?2:(k==1||k==5)?0:1;
  bool rolling=vol&&((k==5&&j%7!=2)||(k==1&&j%4!=1));
  UMaterialInstanceDynamic* ink=nullptr;Mesh* card=nullptr;
  if(!sky.Sheets.Enabled){
  ink=UMaterialInstanceDynamic::Create(rolling?vol:group==0?flame:group==1?veil:light,Stage);
  card=NewMesh(ink);
  Paint(card,{{0,-.5,.5},{0,.5,.5},{0,.5,-.5},{0,-.5,-.5}},{0,1,2,2,3,0},{C::White,C::White,C::White,C::White},{{0,0},{1,0},{1,1},{0,1}});
  card->SetVisibility(false);}
  sky.Puffs.Add({card,ink,V(s.FRand(),s.FRand(),s.FRand()),float(j*2.3999632),s.FRand(),k,rolling});
 }
}
void FTableau::Spectacle(const FTarget& event){
 V center=event.Pos;
 auto& sky=SkyBurst;sky.Pos=center;sky.Start=Time;
 sky.Range=event.Giant?(1.08+.179*event.Grade):(Size==0?.76:Size==1?1.:1.19);
 if(event.Giant){
  sky.Pos.Z=FMath::Max(95.,center.Z*.49);
  sky.Light->SetAttenuationRadius(20100.*sky.Range);
 }else sky.Light->SetAttenuationRadius(18100.);
 sky.Light->SetWorldLocation(center+V(0,0,1990));
 Sound(Rumble,.59,.72);NextThud=Time+3.95;
 UE_LOG(LogTemp,Display,TEXT("SKY_BURST frame=%d"),Frame);
}
void FTableau::UpdateStorm(){
 auto& sky=SkyBurst;if(!sky.Light)return;
 double t=Time-sky.Start;
 if(t>10.3&&!sky.Live)return;
 bool active=t>=0&&t<10.12;
 sky.Live=active;
 double scale=sky.Range;
 double light=FMath::Min(1.,t*9.)*exp(-t*1.62)+.058*exp(-t*.64);
 sky.Light->SetIntensity(active&&Extra>0?float((QuietFlash?.24:1.)*light*105000000.):0.f);
 int k=0;
 for(auto& p:sky.Puffs){
  int index=k++;bool cheap=Extra<=0?(index%4!=0):Extra==1?(index%2!=0):Extra==2?(index%5==0):false;
  if(p.Kind==7&&Extra<2)cheap=cheap||index%3==0;
  if(!active||cheap){if(p.Card&&p.Card->IsVisible())p.Card->SetVisibility(false);continue;}
  double age=FMath::Max(0.,t-.07*p.Seed),u=p.Bias.X,v=p.Bias.Y,r=p.Bias.Z;
  double angle=p.Angle+.061*age;
  V side(cos(angle),sin(angle),0),up=V::UpVector,q=V::ZeroVector;
  double sz=0.,a=0.,ratio=1.,roll=p.Seed*360.+t*9.,cell=-1.;
  C color=C::Black;
  double lift=1.-exp(-age*.82),spread=1.-exp(-3.1*age);
  switch(p.Kind){
   case 0:{
    q=up*(280.+r*490.);sz=(5200.+6400.*u)*smooth(age*8.);
    color=C(16,8.5f,3.7f);a=.81*exp(-age*6.7)*(QuietFlash?.21:1.);break;
   }
   case 1:{
    q=side*(1100.+2550.*u)*spread+up*((1360.+4180.*r)*lift+572.*spread);
    sz=(3300.+3500.*v)*spread;ratio=1.14;
    if(p.Rolling){roll+=u*94.-47.;ratio=1.013+.18*v;}
    a=(p.Rolling?.94:.667)*smooth(age*11.)*smooth((2.43+.76*r-age)/1.64);
    cell=sat(age/(2.21+1.35*r)+.09*u);color=C(2.37f,1.27f,.74f)*float(.67+1.8*exp(-age*1.92));break;
   }
   case 2:{
    double h=600.+u*8650.;q=up*(h*lift+age*65.)+side*((260.+v*1360.)*(1.-.23*u)*lift);
    sz=(1880.+1480.*v)*(1.+.069*age)*lift;ratio=1.5;
    color=FMath::Lerp(C(.195f,.12f,.073f),C(.48f,.446f,.403f),float(sat((age+v)*.126)));
    a=.78*smooth((age-.19)*2.)*smooth((9.-age)*.21);break;
   }
   case 3:{
    double drift=1.-exp(-age*.44);double curl=age*1.48+u*3.56;
    q=side*(1850.+(3450.+2100.*v)*drift+790.*sin(curl))*lift;
    q+=up*((7770.+1750.*r+1060.*cos(curl))*lift+age*183.);
    sz=(3440.+2610.*v)*lift*(1.+age*.066);ratio=.69+.36*r;
    a=.86*smooth((age-.39)*1.6)*smooth((9.8-age)*.251);roll+=age*11.;
    color=FMath::Lerp(C(.203f,.107f,.059f),C(.363f,.336f,.318f),float(sat(.16*r+age*.102)));break;
   }
   case 4:{
    q=side*(4300.+6100.*v)*(1.-exp(-age*1.34))+up*(340.+r*433.+age*(98.+80.*v));
    sz=(3530.+3580.*r)*spread+age*352.;ratio=.39+.27*v;roll=p.Seed*29.-14.;
    a=.72*smooth(age*3.4)*smooth((5.31-age)*.277);color=C(.412f,.32f,.249f);break;
   }
   case 5:{
    double curl=age*1.43+v*2.36;double w=1.-exp(-age*.44);
    q=side*(2210.+(3300.+1380.*v)*w+1140.*sin(curl))*lift+up*((6760.+1510.*r+950.*cos(curl))*lift+age*142.);
    sz=(2450.+2760.*u)*lift;cell=sat(age/(3.7+1.79*r)+.102*v);roll+=age*14.;
    a=.87*smooth((age-.21)*1.96)*smooth((5.25-age)*.43);
    color=C(2.1f,1.29f,.65f);
    if(p.Rolling){
     color*=float(1.16+.63*exp(-age*.27));
     roll+=63.*sin(u*4.+age*.328);ratio=.88+.27*r;
     cell=sat((age+u*.52)/(4.23+1.63*v));
    }else a*=.51;break;
   }
   case 6:{
    q=side*(2000.+3200.*r)*spread+up*(2600.+v*3300.)*lift;
    sz=(2380.+3480.*v)*spread;a=.31*smooth(age*6.)*exp(-age*.89);
    color=C(7.28f,2.3f,.36f);break;
   }
   case 7:{
    // Granular, fading front. Wisps follow a corrugated band instead of a drawn line.
    double bend=p.Angle+.04*r;
    double e=1.-exp(-age*1.47);
    double radius=(18300.+1400.*v+480.*cos(bend*5.))*e;
    q=V(cos(bend)*radius,sin(bend)*radius,
      175.+u*180.+age*(110.+r*62.)-sky.Pos.Z/scale);
    sz=(2860.+2040.*u)*e+440.;ratio=.22+.24*r;
    roll=13.*r-6.5; a=(.845-.223*v)*smooth(age*7.)*smooth((2.82+.68*r-age)*.485);
    color=FMath::Lerp(C(1.7f,.91f,.53f),C(.624f,.525f,.43f),float(smooth(age*.986)));break;
   }
   case 8:{
    // A continuous brighter crown catches the sky, with a darker, turning underside.
    double h=1.-exp(-age*.53),turn=age*.97+v*3.84;
    q=side*(670.+(3450.+2040.*v)*h+840.*sin(turn))*lift;
    q+=up*((9030.+1070.*u+740.*cos(turn))*lift+age*162.);
    sz=(3520.+2220.*u)*lift*(1.+age*.059);ratio=.72+.22*v;roll-=age*16.;
    a=.77*smooth((age-.56)*.85)*smooth((10.-age)*.277);
    color=FMath::Lerp(C(.371f,.234f,.132f),C(.62f,.578f,.533f),float(sat(age*.17)));break;
   }
  }
  if(QuietFlash&&(p.Kind==0||p.Kind==1||p.Kind==5||p.Kind==6))a*=.43;
  if(a<.006||sz<6.){if(p.Card&&p.Card->IsVisible())p.Card->SetVisibility(false);continue;}
  auto pos=sky.Pos+(q+V(-age*74.,age*38.,0))*scale;
  double near=sat((V::Dist(Eye,pos)-80.)/FMath::Max(200.,sz*.48));
  if(near<.02){if(p.Card&&p.Card->IsVisible())p.Card->SetVisibility(false);continue;}
  if(p.Ink&&cell>=0.)Flicker(p.Ink,cell,p.Rolling);
  auto face=(Eye-pos).Rotation();face.Roll=roll;
  if(sky.Sheets.Enabled){
   int style=(p.Kind==0||p.Kind==6)?1:(p.Kind==1||p.Kind==5)?(p.Rolling?3:2):0;
   sky.Sheets.Push(style,sky.Pos,Eye,pos,face,scale*sz,scale*sz*ratio,color,a*near,cell);
   continue;
  }
  p.Card->SetWorldLocationAndRotation(pos,face);p.Card->SetWorldScale3D(V(1,scale*sz,scale*sz*ratio));
  p.Ink->SetVectorParameterValue(TEXT("Color"),color);p.Ink->SetScalarParameterValue(TEXT("Opacity"),float(a*near));
  p.Card->SetVisibility(true);
 }
 sky.Sheets.Finish(sky.Pos);
}
