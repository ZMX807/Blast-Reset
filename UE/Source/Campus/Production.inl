// Three continuous production timelines. Geometry is always the runtime mesh.
// The assembly take separates existing wall courses and slabs for display.
// It never changes the intact geometry or the collision data used by the game.
void FTableau::AssemblyTrack(double f){
 if(Drawing)Drawing->SetScalarParameterValue(TEXT("Opacity"),float(1.-smooth((f-122.)/164.)));
 if(Lifts.IsEmpty()){
  auto part=[&](Mesh* mesh,const FBox& bounds,double first,double duration,V offset,int axis,double from){
   mesh->SetVisibility(false);
   V pivot=bounds.GetCenter();pivot.Z=bounds.Min.Z;
   Lifts.Add(FLift{mesh,pivot,offset,first,duration,from,axis,false});
  };
  for(auto& batch:Batches){
   const int id=batch.Tag;
   if(id==12)continue;
   const FBox& b=batch.FullBounds;
   const V p=b.GetCenter();
   const double u=sat((p.Y+30800.)/62000.),v=sat((p.X+21100.)/40200.);
   if(!Structure(id)){
    const double along=.66*u+.34*v;
    switch(id){
    case 13:part(batch.Model,b,36.+98.*along,72.,V(0,0,-117.),0,1.);break;
    case 14:part(batch.Model,b,121.+89.*along,59.,V(0,0,-154.),3,.01);break;
    case 15:case 16:
     part(batch.Model,b,2673.+184.*along+(id==16?24.:0.),86.,V(0,0,-92.),3,.001);break;
    case 17:part(batch.Model,b,871.+91.*v,59.,V(0,0,-440.),0,1.);break;
    case 20:part(batch.Model,b,173.+58.*v,91.,V(0,0,-190.),3,.05);break;
    case 21:case 23:case 42:
     part(batch.Model,b,262.+95.*(.89*v+.11*u)+(id==23?63.:0.),64.,V(0,0,-122.),3,.03);break;
    case 25:part(batch.Model,b,2221.,107.,V(0,0,-435.),0,1.);break;
    default:part(batch.Model,b,142.,101.,V(0,0,-326.),0,1.);break;
    }
    continue;
   }
   // Stage each existing section per floor. UVs are still computed from
   // final world coordinates, so no texture changes on the last frame.
   batch.Model->SetVisibility(false);
   TMap<int,TArray<int>> floors;
   for(int index:batch.Members){
    const auto& panel=Tiles[index];
    int level=FMath::Max(0,FMath::FloorToInt(panel.Core.GetCenter().Z/380.));
    int type=panel.Role==2?0:panel.Role==1?1:2;
    floors.FindOrAdd(level*3+type).Add(index);
   }
   double t=788.,span=215.,run=60.;
   switch(id){
   case 22:t=321.;span=176.;break;
   case 24:case 43:case 44:t=424.;span=115.;run=38.;break;
   case 1:case 2:case 28:case 29:case 30:case 31:t=565.+(id%3)*12.;span=169.;break;
   case 26:case 27:t=613.;span=195.;break;
   case 3:case 5:case 32:case 33:case 34:t=795.+(id%4)*16.;span=193.;break;
   case 10:case 11:t=905.;span=151.;break;
   case 9:t=1098.;span=353.;run=73.;break;
   case 6:case 7:case 35:t=1444.+(id%3)*24.;span=143.;run=58.;break;
   case 8:case 36:case 37:case 38:case 39:case 40:case 41:
    t=1671.+(id==8?0.:18.);span=171.;run=57.;break;
   case 4:t=1937.;span=201.;run=73.;break;
   case 19:t=2456.;span=149.;run=72.;break;
   default:break;
   }
   const FBox& shell=Houses[id].Bounds;
   for(auto& row:floors){
    FScreenBatch section;
    section.Model=NewMesh(Envelope);
    section.Tag=id;section.Members=MoveTemp(row.Value);
    section.Draw(Tiles);
    const int lane=row.Key%3;
    const FBox& extent=section.FullBounds;
    const V q=extent.GetCenter(),d=shell.GetSize();
    const double along=d.Y>d.X?sat((q.Y-shell.Min.Y)/d.Y):sat((q.X-shell.Min.X)/d.X);
    const double level=sat(row.Key/3.*380./FMath::Max(130.,d.Z));
    double when=t+span*(.72*level+.23*along+.051*lane);
    if(id==9)when+=111.*smooth((along-.30)/.70);
    if(id==8)when=t+span*(.57*sat((q.X-shell.Min.X)/d.X)+.37*level+.04*lane);
    const double gap=lane==0?133.:lane==1?49.:91.;
    part(section.Model,extent,when,run,V(0.,0.,gap),3,lane==0?.95:lane==2?.40:.12);
   }
  }
  UE_LOG(LogTemp,Display,TEXT("ASSEMBLY_TRACK elements=%d"),Lifts.Num());
 }
 int done=0;
 for(auto& part:Lifts){
  if(part.Done){++done;continue;}
  if(f<part.Start)continue;
  const double a=smooth((f-part.Start)/part.Span);
  const double amt=FMath::Lerp(part.Scale,1.,a);
  V scale=part.Axis==3?V(1.,1.,amt):V::OneVector;
  const V at=part.Anchor-part.Anchor*scale+part.Gap*(1.-a);
  if(!part.Item->IsVisible())part.Item->SetVisibility(true);
  part.Item->SetWorldTransform(FTransform(FQuat::Identity,at,scale));
  if(a>=1.){part.Done=true;++done;}
 }
 if(f==3100.)UE_LOG(LogTemp,Display,TEXT("ASSEMBLY_READY %d / %d"),done,Lifts.Num());
}

// Compose two views of the exact same tick. There is only one Chaos scene,
// one set of transforms and one audio event list. Warm the side camera
// before it appears so temporal history is never carried in from a cut.
static bool SplitRoll(int n){return (n>=186&&n<546)||(n>=1500&&n<1740);}
void FTableau::SyncDust(){
 for(int i=0;i<BDust.Num();++i){
  auto& cloud=DustCloud[i];
  auto* card=BDust[i];
  bool active=cloud.Card->IsVisible();
  if(active){
   const V p=cloud.Card->GetComponentLocation();
   FRotator face=(BCamera->GetComponentLocation()-p).Rotation();
   face.Roll=cloud.Card->GetComponentRotation().Roll;
   card->SetWorldLocationAndRotation(p,face);
   card->SetWorldScale3D(cloud.Card->GetComponentScale());
  }
  if(card->IsVisible()!=active)card->SetVisibility(active);
 }
}
void FTableau::OtherAngle(int n){
 BRecording=false;
 if(!((n>=150&&n<546)||(n>=1464&&n<1740)))return;
 if(Snap&&n%24!=0)return;
 if(!BCamera){
  auto* cap=NewObject<USceneCaptureComponent2D>(Stage);
  cap->bCaptureEveryFrame=false;
  cap->bCaptureOnMovement=false;
  cap->bAlwaysPersistRenderingState=true;
  cap->CaptureSource=SCS_FinalColorLDR;
  cap->PostProcessSettings=Cam->GetCameraComponent()->PostProcessSettings;
  cap->PostProcessBlendWeight=1.f;
  auto* target=NewObject<UTextureRenderTarget2D>(cap);
  target->ClearColor=C::Black;
  target->TargetGamma=2.2f;
  target->InitCustomFormat(Width,Height,PF_B8G8R8A8,true);
  target->UpdateResourceImmediate(true);
  cap->TextureTarget=target;
  cap->RegisterComponent();
  BCamera=cap;
  for(auto& fx:Bursts){
   if(!fx.Sheets.Enabled)continue;
   fx.SideSheets=MakeUnique<FSheetSet>();
   SetupSheet(*fx.SideSheets,false);
   for(auto& plane:fx.Sheets.Planes)if(plane.Draw)cap->HideComponent(plane.Draw);
   for(auto& plane:fx.SideSheets->Planes)if(plane.Draw)plane.Draw->SetVisibleInSceneCaptureOnly(true);
  }
  if(!GpuMist)for(auto& cloud:DustCloud){
   cap->HideComponent(cloud.Card);
   auto* item=NewMesh(cloud.Ink);
   Paint(item,{{0,-.5,.5},{0,.5,.5},{0,.5,-.5},{0,-.5,-.5}},{0,1,2,2,3,0},{C::White,C::White,C::White,C::White},{{0,0},{1,0},{1,1},{0,1}});
   item->SetCastShadow(false);item->SetVisibleInSceneCaptureOnly(true);
   item->SetVisibility(false);BDust.Add(item);
  }
 }
 const bool early=n<900;
 const double a=sat((n-(early?186.:1500.))/(early?360.:240.));
 const V centre=early?W(191.+5.*a,9.-3.*a,115.):W(423.,12.-4.*a,264.);
 const FRotator r=early?FRotator(-37.+22.*a,-60.+27.*a,0.):FRotator(-20.-27.*a,54.+24.*a,0.);
 const V pos=centre-r.Vector()*(early?10400.-1770.*a:16700.+1750.*a);
 BCamera->FOVAngle=early?58.f:62.f;
 BCamera->SetWorldLocationAndRotation(pos,r);
 BCamera->bCameraCutThisFrame=(n==150||n==1464);
 BRecording=true;
 BCamera->CaptureSceneDeferred();
}
void FTableau::CompositeAngles(int n,TArray<FColor>& pixels,FIntPoint size){
 if(!BCamera||!SplitRoll(n))return;
 TArray<FColor> side;
 const int w=size.X,h=size.Y,half=w/2,margin=FMath::Max(1,w/580);
 FReadSurfaceDataFlags options(RCM_UNorm);options.SetLinearToGamma(false);
 if(!BCamera->TextureTarget->GameThread_GetRenderTargetResource()->ReadPixels(side,options)||side.Num()!=w*h){
  UE_LOG(LogTemp,Error,TEXT("SECOND_CAMERA_MISSING n=%d"),n);return;
 }
 // Store each complete sensor frame before the editorial centre crops.
 // The A and B clips are independent, native-resolution camera originals.
 if(!TwinTakes){
  for(const TCHAR* angle:{TEXT("A"),TEXT("B")})
   IFileManager::Get().MakeDirectory(*(Folder/angle),true);
 }
 auto& wraps=FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
 auto writeTake=[&](const TCHAR* angle,const TArray<FColor>& raster){
  auto jpg=wraps.CreateImageWrapper(EImageFormat::JPEG);
  const FString path=Folder/angle/FString::Printf(TEXT("%05d.jpg"),n);
  if(!jpg->SetRaw(raster.GetData(),int64(w)*h*4,w,h,ERGBFormat::BGRA,8)||
     !FFileHelper::SaveArrayToFile(jpg->GetCompressed(98),*path)){
   UE_LOG(LogTemp,Error,TEXT("ISOLATED_TAKE_FAILURE n=%d camera=%s"),n,angle);
  }
 };
 writeTake(TEXT("A"),pixels);writeTake(TEXT("B"),side);
 for(int y=0;y<h;y++){
  FColor* dst=pixels.GetData()+y*w;
  FMemory::Memmove(dst,dst+w/4,half*sizeof(FColor));
  FMemory::Memcpy(dst+half,side.GetData()+y*w+w/4,(w-half)*sizeof(FColor));
  for(int x=half-margin;x<half+margin;x++)dst[x]=FColor(13,26,33,255);
 }
 ++TwinTakes;
}


void FTableau::GalleryTrack(int n){
 const double f=FMath::Max(0,n);
 auto u=[&](int s,int e){return sat((f-s)/double(e-s));};
 auto edit=[&](int start,int end){
  if(n==start&&PC->PlayerCameraManager)PC->PlayerCameraManager->SetGameCameraCutThisFrame();
  return u(start,end);
 };
 auto view=[&](V centre,double yaw,double pitch,double radius,double fov=55.){
  Goal=Look=centre;Yaw=yaw;Pitch=pitch;Distance=Range=radius;Fov=fov;
 };
 // Keep shadow coverage constant during a take. Change the cascade
 // reach only at cuts, preserving detail on the smallest close-up.
 if(FilmSun){
  if(ShotID==14){
   switch(n){
    case -48:case 3312:FilmSun->SetDynamicShadowDistanceMovableLight(130000.f);break;
    case 300:case 2472:FilmSun->SetDynamicShadowDistanceMovableLight(52000.f);break;
    case 1125:FilmSun->SetDynamicShadowDistanceMovableLight(15900.f);break;
    case 1440:FilmSun->SetDynamicShadowDistanceMovableLight(49300.f);break;
    case 2220:FilmSun->SetDynamicShadowDistanceMovableLight(7800.f);break;
    default:break;
   }
  }else if(ShotID==15){
   if(n==1740)FilmSun->SetDynamicShadowDistanceMovableLight(129000.f);
   if(n==2538)FilmSun->SetDynamicShadowDistanceMovableLight(58100.f);
  }
 }
 if(ShotID==14){
  AssemblyTrack(f);
  if(f<300){
   const double a=edit(0,300);view(W(327.+7.*a,1.9,257.+8.*a),-6.+10.*a,74.-17.*a,936.-112.*a,55.);
  }else if(f<600){
   const double a=edit(300,600);view(W(119.-22.*a,3.8,292.-9.*a),-68.-27.*a,45.-23.*a,297.-92.*a,55.);
  }else if(f<870){
   const double a=edit(600,870);view(W(164.+37.*a,3.8+9.2*a,111.),-25.+37.*a,31.-21.*a,151.-53.*a,53.);
  }else if(f<1125){
   const double a=edit(870,1125);view(W(550.+21.*a,9.,87.+105.*a),-62.+46.*a,43.-19.*a,210.-70.*a,53.);
  }else if(f<1440){
   const double a=edit(1125,1440);view(W(355.+36.*a,2.+15.9*a,271.),31.-43.*a,9.+10.*a,71.-28.*a,52.);
  }else if(f<1698){
   const double a=edit(1440,1698);view(W(408.+29.*a,15.,256.-52.*a),-21.+31.*a,12.+27.*a,174.+107.*a,56.);
  }else if(f<1944){
   const double a=edit(1698,1944);view(W(423.,6.+5.*a,215.-28.*a),-133.+49.*a,49.-17.*a,154.-45.*a,56.);
  }else if(f<2220){
   const double a=edit(1944,2220);view(W(410.-10.*a,8.,91.),162.+38.*a,28.-9.*a,166.-50.*a,56.);
  }else if(f<2472){
   const double a=edit(2220,2472);view(W(423.48,1.83+.27*a,145.),-11.+15.*a,10.-8.*a,14.6-5.7*a,48.);
  }else if(f<2694){
   const double a=edit(2472,2694);view(W(423.5,6.9,395.-10.*a),-27.+34.*a,17.-10.*a,129.-39.*a,57.);
  }else if(f<3000){
   const double a=edit(2694,3000);view(W(407.+29.*a,4.7+3.*a,343.-40.*a),27.-43.*a,49.-38.*a,218.-102.*a,58.);
  }else if(f<3312){
   const double a=edit(3000,3312);view(W(420.+7.*a,12.+2.*a,271.-5.*a),-17.+28.*a,5.+13.*a,70.+85.*a,55.);
  }else{
   const double a=edit(3312,3599);view(W(389.-61.*a,12.-7.*a,258.-26.*a),-22.+23.*a,31.+25.*a,469.+383.*a,56.);
  }
  return;
 }
 if(ShotID==16){
  // Complete revolution at continuous, non-zero angular speed. Lift and
  // frame are evaluated analytically rather than keyed at quadrant changes.
  Opt.Shake=0;
  const double a=u(0,3599);
  double yaw=-7.+360.*(a-.057*sin(a*2.*PI));
  const double angle=yaw*PI/180.;
  const double pitch=35.7+8.8*cos(2.*angle)+6.9*cos(4.*angle)+3.3*sin(3.*angle);
  const FRotator r(-pitch,yaw,0.);
  const V fw=r.Vector(),rt=r.RotateVector(V::RightVector),up=r.RotateVector(V::UpVector);
  const FBox& box=Houses[12].Bounds;
  const double field=55.6;
  const double tanH=tan(field*PI/360.);
  V focus=box.GetCenter();focus.Z=1800.;
  // Shift the axis toward the foreground to compensate for perspective.
  focus-=V(fw.X,fw.Y,0.)*(2630.+850.*cos(4.*angle));
  const V ext=box.GetExtent();
  double distance=700.;
  for(int i:{-1,1})for(int j:{-1,1})for(int k:{0,1}){
   const V p=box.GetCenter()+V(i*ext.X,j*ext.Y,k*2750.)-focus;
   for(double test:{FMath::Abs(p.Dot(rt))/(tanH*.927),FMath::Abs(p.Dot(up))/(tanH*.909*.5625)}){
    const double minimum=(test-p.Dot(fw))*.01;
    const double diff=FMath::Abs(distance-minimum);
    distance=FMath::Max(distance,minimum)+FMath::Loge(1.+exp(-.055*diff))/.055;
   }
  }
  view(focus,yaw,pitch,distance,field);
  if(n==112){SelectMode(2);Size=2;Key(EKeys::B,IE_Pressed);}
  if(n==3300&&Infinite)Key(EKeys::B,IE_Pressed);
  if(n>=0&&(n%300==0||n==3599))
   UE_LOG(LogTemp,Display,TEXT("ORBIT_FRAME n=%d yaw=%.6f angle=%.2f distance=%.2f cells=%d"),n,yaw,pitch,distance,StormTotal);
  return;
 }
 // One destruction take with edited primary cameras and two short split
 // sections. No resets, no changes to physical time, no replayed fractures.
 Opt.Shake=0;
 auto click=[&](double x,double y,int style,int strength){
  SelectMode(style);Size=strength;
  Mouse=FVector2D(Width*x,Height*y);
  Key(EKeys::LeftMouseButton,IE_Pressed);Key(EKeys::LeftMouseButton,IE_Released);
 };
 static V closeUp=V::ZeroVector;
 static V smoke=V::ZeroVector;
 auto loose=[&](V reference){
  int best=-1;
  V where=reference;
  for(auto& pair:Piles){
   auto& pile=pair.Value;
   if(!pile.WorldBox.IsValid)continue;
   V middle=pile.WorldBox.GetCenter();
   int value=pile.Keys.Num()*4-FMath::RoundToInt(V::Dist2D(reference,middle)*.044);
   if(value>best){best=value;where=middle;}
  }
  return where;
 };
 if(f<186){
  const double a=edit(0,186);view(W(221.-27.*a,9.+a,123.-8.*a),-37.+23.*a,41.-18.*a,291.-164.*a,52.);
  if(n==101)click(.471,.474,0,2);
 }else if(f<366){
  const double a=edit(186,366);view(W(189.+3.*a,11.,119.),7.+17.*a,6.+12.*a,80.-9.*a,54.);
  if(n==207)click(.428,.54,1,2);
  if(n==291)click(.702,.494,1,2);
 }else if(f<546){
  const double a=edit(366,546);view(W(192.,7.,115.),33.+43.*a,50.+24.*a,98.+12.*a,54.);
  if(n==393)click(.47,.552,1,2);
 }else if(f<840){
  const double a=edit(546,840);view(W(192.,9.-5.*a,115.),7.-19.*a,14.+23.*a,127.-17.*a,58.);
  if(n==550||n==613||n==691)click(n==550?.366:n==613?.63:.483,n==550?.533:.492,1,2);
 }else if(f<1008){
  const double a=edit(840,1008);
  if(closeUp.IsNearlyZero())closeUp=loose(W(192.,3.,115.));
  view(closeUp+V(0.,0.,161.),-42.+46.*a,35.-22.*a,52.-15.*a,55.);
 }else if(f<1218){
  const double a=edit(1008,1218);
  view(W(421.,15.,267.),-29.+21.*a,21.-10.*a,254.-102.*a,57.);
  if(n==1078||n==1150)click(n==1078?.37:.587,.487,1,2);
 }else if(f<1374){
  const double a=edit(1218,1374);view(W(428.,11.,267.),11.+26.*a,7.+11.*a,97.+13.*a,55.);
  if(n==1234||n==1320)click(n==1234?.427:.699,.46,1,2);
 }else if(f<1500){
  const double a=edit(1374,1500);view(W(434.,12.,257.),-59.+19.*a,42.+19.*a,208.-65.*a,55.);
  if(n==1405)click(.325,.556,1,2);
 }else if(f<1740){
  const double a=edit(1500,1740);view(W(423.,11.,264.),-7.+12.*a,17.+13.*a,188.+29.*a,58.);
  if(n==1528||n==1614)click(n==1528?.438:.589,.491,1,2);
 }else if(f<1914){
  const double a=edit(1740,1914);view(W(424.,10.,268.),15.+29.*a,37.+14.*a,198.+252.*a,57.);
  if(n==1772)click(.503,.495,3,2);
  if(SkyBurst.Live)smoke=SkyBurst.Pos;
 }else if(f<2100){
  const double a=edit(1914,2100);
  if(smoke.IsNearlyZero())smoke=W(421.,0.,267.);
  view(smoke+V(0,0,6190.+1840.*a),-59.+60.*a,11.-3.*a,476.+110.*a,57.);
 }else if(f<2340){
  const double a=edit(2100,2340);view(W(387.-71.*a,23.+25.*a,248.-20.*a),35.+28.*a,49.-19.*a,600.+95.*a,57.);
  if(n==2102){SelectMode(2);Size=2;Key(EKeys::B,IE_Pressed);}
 }else if(f<2538){
  const double a=edit(2340,2538);view(W(334.,27.,229.),-13.-17.*a,49.+21.*a,812.+63.*a,56.);
  if(n==2479&&Infinite)Key(EKeys::B,IE_Pressed);
 }else if(f<2724){
  const double a=edit(2538,2724);
  if(n==2538)closeUp=loose(W(431.,5.,269.));
  view(closeUp+V(0.,0.,180.),-20.+51.*a,31.-19.*a,76.-36.*a,52.);
 }else{
  const double a=edit(2724,2879);view(W(423.-18.*a,4.+4.*a,262.),20.-22.*a,32.+34.*a,192.+185.*a,55.);
 }
}
