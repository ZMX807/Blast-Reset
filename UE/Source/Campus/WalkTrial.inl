// Input and camera regression in an isolated fixed-step run.
void FTableau::WalkTrial(){
 static int passed=0,total=0;
 static V savedView,origin,latest;
 static double prevYaw=0.;
 static TWeakObjectPtr<UMaterialInterface> debrisMaterial;
 static TWeakObjectPtr<UPhysicalMaterial> contactMaterial;
 static TWeakObjectPtr<UObject> gcSentinel;
 auto expect=[&](bool state,const TCHAR* test){
  passed+=int(state);total++;
  RecordQA(FString::Printf(TEXT("WALK %s ok=%d pos=(%.0f,%.0f,%.0f) floor=%.1f triangles=%d hits=%d"),
    test,int(state),Walker.X,Walker.Y,Walker.Z,FloorAt(Walker),WalkFaces.Num(),Hits));
 };
 auto tap=[&](FKey key){Key(key,IE_Pressed);Key(key,IE_Released);};
 switch(Frame){
 case 3:
  savedView=Eye;
  debrisMaterial=Rubble;contactMaterial=Gravel;
  break;
 // Force complete collection before any fragments, again after a reset, and
 // while debris is live. The deliberately weak sentinel verifies each purge.
 case 8:case 486:case 704:
  gcSentinel=NewObject<UPhysicalMaterial>(GetTransientPackage());
  if(GEngine)GEngine->ForceGarbageCollection(true);
  break;
 case 15:case 493:case 714:{
  const bool valid=debrisMaterial.IsValid()&&contactMaterial.IsValid();
  RecordQA(FString::Printf(TEXT("WALK_GC frame=%d purged=%d rubble=%d physics=%d"),Frame,int(!gcSentinel.IsValid()),int(debrisMaterial.IsValid()),int(contactMaterial.IsValid())));
  expect(valid&&!gcSentinel.IsValid(),Frame==15?TEXT("cold_gc"):Frame==493?TEXT("reset_gc"):TEXT("active_gc"));
  if(!valid){RecordQA(TEXT("WALK_FAILED collected a scene resource"));FPlatformMisc::RequestExit(false);}
  break;
 }
 case 18:{
  const auto* button=Buttons.FindByPredicate([](const FMenuRect& a){return a.Key==115;});
  if(button){Mouse=(button->Low+button->High)*.5;tap(EKeys::LeftMouseButton);}
  origin=Walker;
  break;
 }
 case 23:expect(OnFoot()&&!PC->bShowMouseCursor&&Launcher&&Launcher->IsVisible(),TEXT("enter"));break;
 case 24:tap(EKeys::W);break;
 case 31:expect(Walker.X>origin.X+.5&&!WalkKeys[0]&&!WalkTapped[0],TEXT("short_tap"));break;
 case 34:Key(EKeys::W,IE_Pressed);break;
 case 116:
  expect(Walker.X>origin.X+190.,TEXT("forward"));latest=Walker;Key(EKeys::W,IE_Released);Key(EKeys::D,IE_Pressed);break;
 case 151:
  expect(Walker.Y>latest.Y+50.,TEXT("right"));Key(EKeys::D,IE_Released);Key(EKeys::A,IE_Pressed);break;
 case 183:
  expect(Walker.Y<latest.Y+103.,TEXT("left"));Key(EKeys::A,IE_Released);prevYaw=WalkYaw;TurnHead(174.,-47.);break;
 case 202:
  expect(WalkYaw>prevYaw+10.&&WalkPitch<2.,TEXT("look"));Key(EKeys::RightMouseButton,IE_Pressed);break;
 case 218:Key(EKeys::S,IE_Pressed);latest=Walker;break;
 case 272:
  expect(Walker.X<latest.X-72.&&Fov<70.,TEXT("reverse_aim"));Key(EKeys::S,IE_Released);Key(EKeys::RightMouseButton,IE_Released);
  TurnHead(-174.,-33.);break;
 case 285:tap(EKeys::LeftMouseButton);break;
 case 317:expect(Shot==1&&Hits==1,TEXT("launch"));break;
 case 360:tap(EKeys::Escape);break;
 case 367:expect(Menu&&PC->bShowMouseCursor&&!WalkHeld,TEXT("menu"));break;
 case 381:MenuTab=3;break;
 case 430:tap(EKeys::Escape);break;
 case 441:expect(!Menu&&!PC->bShowMouseCursor&&Shot==1,TEXT("resume"));break;
 case 445:tap(EKeys::V);break;
 case 468:expect(!OnFoot()&&PC->bShowMouseCursor&&FVector::Dist(savedView,Eye)<3.&&Hits==1,TEXT("switch_back"));break;
 case 483:tap(EKeys::R);tap(EKeys::V);tap(EKeys::Home);origin=Walker;break;
 case 496:Key(EKeys::LeftShift,IE_Pressed);Key(EKeys::W,IE_Pressed);break;
 case 510:Key(EKeys::RightShift,IE_Pressed);Key(EKeys::LeftShift,IE_Released);break;
 case 525:expect(!WalkKeys[4]&&WalkKeys[5]&&MoveRate.Size()>520.,TEXT("two_shift_keys"));break;
 case 636:Key(EKeys::RightShift,IE_Released);Key(EKeys::W,IE_Released);
  expect(Walker.X>origin.X+700.&&Hits==0,TEXT("sprint"));break;
 case 649:TurnHead(341.,-20.);Key(EKeys::LeftMouseButton,IE_Pressed);break;
 case 762:
  Key(EKeys::LeftMouseButton,IE_Released);
  expect(Hits>=2&&Hits<=4,TEXT("repeat"));
  tap(EKeys::H);break;
 case 830:tap(EKeys::H);tap(EKeys::R);break;
 case 839:
  Walker=W(126.25,0,288.9);Walker.Z=FootHeight=FloorAt(Walker);WalkDirty=true;
  WalkPitch=-26.;WalkYaw=0.;Size=0;break;
 case 843:tap(EKeys::N);break;
 case 933:expect(BasinHits==1&&Walker.Z<0.,TEXT("terrain"));break;
 case 958:tap(EKeys::R);break;
 case 986:expect(Walker.Z>=14.&&BasinTiles.IsEmpty(),TEXT("reset"));tap(EKeys::V);tap(EKeys::Escape);MenuTab=2;break;
 case 1030:tap(EKeys::Escape);break;
 case 1040:tap(EKeys::V);tap(EKeys::Home);tap(EKeys::F3);break;
 case 1070:tap(EKeys::F3);tap(EKeys::V);break;
 case 1118:
  expect(!OnFoot()&&PC->bShowMouseCursor&&Hits==0&&!Opt.Monitor,TEXT("end"));
  RecordQA(FString::Printf(TEXT("WALK_FINISHED %d / %d"),passed,total));
  FPlatformMisc::RequestExit(false);break;
 default:break;
 }
}
