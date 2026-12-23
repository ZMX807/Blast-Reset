// Explicitly register our custom procedural primitive's vertex factory during
// loading. The built-in static mesh precache path does not cover this scene.
static void PrewarmCanvasMaterials(){
#if UE_WITH_PSO_PRECACHING
 if(!FApp::CanEverRender())return;
 for(const TCHAR* name:{TEXT("M_Rubble"),TEXT("M_Envelope"),TEXT("M_Bough"),TEXT("M_Surface"),TEXT("M_Dust"),TEXT("M_Radiant"),TEXT("M_BatchLight"),TEXT("M_BatchRoll"),TEXT("M_BatchBlaze"),TEXT("M_BatchDust"),TEXT("M_CinderFlow"),TEXT("M_ContactMist")}){
  FString path=FString::Printf(TEXT("/Game/Look/%s.%s"),name,name);
  UMaterialInterface* mat=LoadObject<UMaterialInterface>(nullptr,*path);
  if(!mat)continue;
  FPSOPrecacheParams cfg;
  cfg.SetMobility(EComponentMobility::Movable);
  cfg.bCastShadow=mat->GetBlendMode()==BLEND_Opaque;
  mat->PrecachePSOs(&FLocalVertexFactory::StaticType,cfg);
 }
#endif
}
void FTableau::ManageIdle(double now){
 if(!Playing)return;
 // Player preference is restored as soon as input or simulation resumes.
 const bool automatic=Opt.Adapt||Eco;
 const bool background=automatic&&FSlateApplication::IsInitialized()&&!FSlateApplication::Get().IsActive();
 const bool canIdle=automatic&&!Menu&&!Left&&!Right&&(!OnFoot()||(!WalkHeld&&!WalkAim&&!Traversing()&&MoveRate.IsNearlyZero()))&&(!Flying()||FlightRate.IsNearlyZero())&&!Infinite&&!SkyBurst.Live&&
  Pending.IsEmpty()&&BusyCount<5&&VisualCount()==0&&Time-LastTap>7.&&
  (Look-Goal).SizeSquared()<1.&&FMath::Abs(Range-Distance)<.02;
 if(!canIdle)LastInteraction=now;
 const bool idle=(background||(canIdle&&now-LastInteraction>5.5))&&(LiveCap>30||LiveCap==0);
 if(idle==Standby)return;
 if(idle&&ActiveScale>WantedScale){SetScreenRatio(WantedScale);LastGpuRoom=-20.;}
 Standby=idle;SLSettings::Set(TEXT("t.MaxFPS"),Standby?30:LiveCap);
}
void FTableau::WakeInput(){
 if(!Playing||Menu)return;
 LastInteraction=FPlatformTime::Seconds();
 if(Standby){Standby=false;SLSettings::Set(TEXT("t.MaxFPS"),LiveCap);}
}
