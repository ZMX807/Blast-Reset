// The menu edits a copy. Display changes are committed only after confirmation.
namespace SLSettings {
using FP=FPreferences;
constexpr int FP::* Values[]={
 &FP::Quality,&FP::Window,&FP::Output,&FP::Scale,&FP::Limit,&FP::Sync,&FP::Adapt,
 &FP::Shadow,&FP::AA,&FP::Effects,&FP::Physics,&FP::AO,&FP::Sharp,&FP::Reduced,
 &FP::Monitor,&FP::Invert,&FP::Shake,&FP::Volume,&FP::Energy,&FP::GuideMode,&FP::MouseSpeed
};
constexpr int RenderScale[]={45,50,60,67,75,82,90,100,110,120};
constexpr int Caps[]={30,45,60,72,90,120,144,165,240,0};
constexpr const TCHAR* Presets[]={TEXT("极简"),TEXT("节能"),TEXT("流畅"),TEXT("均衡"),TEXT("高画质"),TEXT("极致"),TEXT("自定义")};
constexpr const TCHAR* Names[]={
 TEXT("画质预设"),TEXT("窗口模式"),TEXT("输出分辨率"),TEXT("渲染比例"),TEXT("帧率上限"),TEXT("垂直同步"),TEXT("动态性能调节"),
 TEXT("阴影精度"),TEXT("抗锯齿"),TEXT("烟火细节"),TEXT("物理碎片"),TEXT("环境光遮蔽"),TEXT("画面锐度"),TEXT("减弱闪光"),
 TEXT("性能监测"),TEXT("水平旋转"),TEXT("镜头震动"),TEXT("音效音量"),TEXT("电源策略"),TEXT("按键提示"),TEXT("视角灵敏度")
};
constexpr const TCHAR* Hints[]={
 TEXT("选择一档作为起点，再微调各项参数。"),TEXT("无边框模式始终使用桌面分辨率。"),TEXT("更低的分辨率可减轻显卡负担。"),
 TEXT("只改变场景渲染精度，文字保持原分辨率。"),TEXT("限制帧率可以降低功耗和风扇噪声。"),TEXT("可减少画面撕裂，可能增加操作延迟。"),TEXT("显卡优先可在有余量时提高采样精度。节能时暂停增强。"),
 TEXT("低档减少阴影贴图尺寸与远处投影。"),TEXT("时间抗锯齿可减少细线和远景闪烁。"),TEXT("降低烟雾、火星和瞬时光照的开销。"),
 TEXT("限制同时模拟的碎片，落稳的碎片仍可交互。"),TEXT("增加墙角和物体接触处的阴影层次。"),TEXT("适度锐化可改善低渲染比例下的清晰度。"),TEXT("减弱瞬间亮光和云冠高光，适合连续模式。"),
 TEXT("使用 F3 快速显示或收起性能监测。"),TEXT("切换鼠标水平拖动方向。"),TEXT("降低或关闭冲击时的镜头抖动。"),TEXT("调整游戏中的所有效果音。"),TEXT("自动模式下断电时降低渲染和物理开销，接电后恢复。"),
 TEXT("自动提示会在进入游戏或切换视角后淡出。"),TEXT("调整第一人称与自由视角的鼠标转向速度。")
};
constexpr int Limits[]={5,2,0,9,9,1,2,4,3,4,4,3,8,1,2,1,2,10,2,2,10};
static int& Value(FP& p,int n){return p.*Values[n];}
static int Get(const FP& p,int n){return p.*Values[n];}
static void Set(const TCHAR* key,float value){
 if(auto var=IConsoleManager::Get().FindConsoleVariable(key))var->Set(value,ECVF_SetByConsole);
}
}
int FTableau::MaxOption(int key)const{return key==2?Outputs.Num()-1:SLSettings::Limits[key];}
FString FTableau::OptionName(int key)const{return SLSettings::Names[key];}
FString FTableau::OptionText(int key)const{
 int n=SLSettings::Get(Edit,key);
 switch(key){
  case 0:return SLSettings::Presets[n];
  case 1:return n==0?TEXT("窗口"):n==1?TEXT("无边框"):TEXT("全屏");
  case 2:{
   if(Edit.Window==1)return TEXT("桌面分辨率");
   auto p=Outputs[n];return FString::Printf(TEXT("%d × %d"),p.X,p.Y);
  }
  case 3:return FString::Printf(TEXT("%d%%"),SLSettings::RenderScale[n]);
  case 4:return n==9?FString(TEXT("不限")):FString::FromInt(SLSettings::Caps[n]);
  case 6:return n==2?TEXT("显卡优先"):n?TEXT("自动平衡"):TEXT("关闭");
  case 7:case 9:case 10:case 11:
   if(key==10)return SLSettings::Presets[n+1];
   if(key==9&&n==0)return TEXT("极简");
   return n==0?TEXT("关闭"):n==1?TEXT("低"):n==2?TEXT("中"):n==3?TEXT("高"):TEXT("很高");
  case 8:return n==0?TEXT("关闭"):n==1?TEXT("FXAA"):n==2?TEXT("TAA"):TEXT("TAA 高");
  case 12:return FString::Printf(TEXT("%d%%"),n*10);
  case 14:return n==0?TEXT("关闭"):n==1?TEXT("精简"):TEXT("详细");
  case 15:return n?TEXT("反向"):TEXT("标准");
  case 16:return !n?TEXT("关闭"):n==1?TEXT("轻微"):TEXT("正常");
  case 18:return n==0?TEXT("保持画质"):n==1?TEXT("自动"):TEXT("始终节能");
  case 19:return n==0?TEXT("关闭"):n==1?TEXT("自动淡出"):TEXT("常显");
  case 20:return FString::Printf(TEXT("%d%%"),n*15+25);
  case 17:return FString::Printf(TEXT("%d%%"),n*10);
  default:return n?TEXT("开启"):TEXT("关闭");
 }
}
void FTableau::Preset(FPreferences& p,int q){
 q=FMath::Clamp(q,0,5);
 constexpr int profile[6][7]={{1,0,1,0,0,0,2},{2,1,1,1,1,0,3},{4,1,2,2,1,1,3},{5,2,2,2,2,1,3},{7,3,3,3,3,2,3},{7,4,3,4,4,3,4}};
 auto a=profile[q];p.Quality=q;p.Scale=a[0];p.Shadow=a[1];p.AA=a[2];p.Effects=a[3];p.Physics=a[4];p.AO=a[5];p.Sharp=a[6];
}
bool FTableau::Available(int index,int window)const{
 if(!Outputs.IsValidIndex(index))return false;
 FIntPoint p=Outputs[index];
 if(window==1)return p==Desktop;
 if(window==2)return NativeModes.Contains(p);
 return p.X<=Desktop.X&&p.Y<=Desktop.Y;
}
int FTableau::MatchMode(FIntPoint dims,int window)const{
 int best=Outputs.Num()-1;
 double score=1.e20;
 for(int j=0;j<Outputs.Num();j++){
  if(!Available(j,window))continue;
  FIntPoint d=Outputs[j]-dims;
  double cost=double(d.X)*d.X+double(d.Y)*d.Y;
  if(cost<score){score=cost;best=j;}
 }
 return best;
}
void FTableau::DetectModes(FIntPoint dims){
 Desktop=dims;
 NativeModes.Reset();NativeModes.Add(Desktop);
 if(Playing){
  FScreenResolutionArray modes;
  if(GDynamicRHI&&GDynamicRHI->RHIGetAvailableResolutions(modes,true)){
   for(const auto& item:modes){
    if(item.Width<800||item.Height<500||item.Width>8192||item.Height>8192)continue;
    FIntPoint p(int(item.Width),int(item.Height));
    NativeModes.AddUnique(p);
    if(p!=Desktop)Outputs.AddUnique(p);
   }
  }
  Outputs.Remove(Desktop);
  Outputs.Sort([](const FIntPoint& a,const FIntPoint& b){return a.X==b.X?a.Y<b.Y:a.X<b.X;});
 }
 Outputs.Add(Desktop);
 if(Playing){
  FIntPoint ideal(FMath::Min(1600,FMath::Max(800,dims.X-96)),FMath::Min(900,FMath::Max(500,dims.Y-94)));
  DefaultOutput=MatchMode(ideal,0);
  Opt.Output=DefaultOutput;
 }
}
void FTableau::LoadPrefs(){
 FString json;TArray<FString> list;
 if(!FFileHelper::LoadFileToString(json,*PreferencesFile))return;
 json.ParseIntoArray(list,TEXT(","),false);
 const int count=UE_ARRAY_COUNT(SLSettings::Values);
 if(list.Num()<3)return;
 const int saved=list[0]==TEXT("SL7b")?19:list[0]==TEXT("SL7c")?count:0;
 if(!saved||list.Num()!=saved+3)return;
 FPreferences p;
 for(int k=0;k<saved;k++){
  if(!list[k+1].IsNumeric())return;
  SLSettings::Value(p,k)=FMath::Clamp(FCString::Atoi(*list[k+1]),0,k==0?6:MaxOption(k));
 }
 FIntPoint dims(FCString::Atoi(*list[saved+1]),FCString::Atoi(*list[saved+2]));
 if(dims.X<640||dims.Y<360||dims.X>32768||dims.Y>32768)return;
 p.Output=MatchMode(dims,p.Window==1?0:p.Window);
 Opt=p;
}
void FTableau::SavePrefs(){
 if(!Playing)return;
 FString line=TEXT("SL7c");
 for(int k=0;k<int(UE_ARRAY_COUNT(SLSettings::Values));k++)line+=FString::Printf(TEXT(",%d"),SLSettings::Get(Opt,k));
 line+=FString::Printf(TEXT(",%d,%d"),Outputs[Opt.Output].X,Outputs[Opt.Output].Y);
 if(!FFileHelper::SaveStringToFile(line,*PreferencesFile,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
  UE_LOG(LogTemp,Warning,TEXT("Settings file is read-only"));
}
void FTableau::SetScreenRatio(int value){
 ActiveScale=value;SLSettings::Set(TEXT("r.ScreenPercentage"),value);
}
// Some DX11 drivers include waiting for the next present in their GPU
// timestamps. Compare the sample to the delivered rate, never to an adapter
// name. A missed deadline still allows the controller to reduce the load.
bool FTableau::PacingCounter()const{
 if(RHIGetInterfaceType()!=ERHIInterfaceType::D3D11||MeanGPU<=0.||MeanFps<=1.)return false;
 return FMath::Abs(MeanGPU*MeanFps-1000.)<38.;
}
void FTableau::ScaleController(double now){
 if((!Playing&&!Timed)||Menu||!Opt.Adapt||now<AdaptAt||Samples.Num()<40)return;
 AdaptAt=now+.82;
 const int limit=LiveCap;
 double target=1000./(limit?limit:60);
 int lower=FMath::Max(45,WantedScale-28);
 // Let slow machines do less secondary work. Existing rigid bodies continue
 // until contact and rest. A real hit always takes priority over automatic effects.
 int activeFloor=FMath::Max(92,BodyCeiling*47/100);
 const double budget=FMath::Max(7.,target);
 bool pressure=(MeanGT>budget*1.03&&MeanGPU<budget*.89&&MeanFps<.90*(limit?limit:60)&&Debris.Num()>=MaxBodies*.42)||(MeanSim>budget*.212)||(MeanSim>budget*.12&&MeanFps<.84*(limit?limit:60)&&MeanGPU<target*.865);
 if(pressure&&MaxBodies>activeFloor)
  MaxBodies=FMath::Max(activeFloor,MaxBodies-BodyCeiling/9);
 else if(MeanSim<budget*.099&&MeanGT<budget*.80&&MaxBodies<BodyCeiling)
  MaxBodies=FMath::Min(BodyCeiling,MaxBodies+BodyCeiling/17);
 // Increase scene sampling only in the explicit GPU-priority mode. Leave
 // headroom for transient overdraw. Idle and battery never request extra work.
 if(MeanGPU<.01)return;
 if(PacingCounter()&&MeanFps>=(limit?limit:60)*.98){
  if(ActiveScale>WantedScale)SetScreenRatio(WantedScale);
  else if(ActiveScale<WantedScale&&LowFps>=(limit?limit:60)*.90)
   SetScreenRatio(FMath::Min(WantedScale,int(ActiveScale)+2));
  return;
 }
 const bool boost=Opt.Adapt==2&&!Eco&&!OnBattery;
 const bool working=(OnFoot()&&(WalkHeld||Traversing()||MoveRate.SizeSquared()>1.))||(Flying()&&FlightRate.SizeSquared()>1.)||Infinite||BusyCount>3||!Pending.IsEmpty()||SkyBurst.Live||Time-LastTap<4.0||
   Left||Right||FMath::Abs(Range-Distance)>.5;
 const double cost=FMath::Max(MeanGT,MeanRT);
 if(working&&MeanGPU<target*.61&&MeanGPU<cost*.94)LastGpuRoom=now;
 int upper=boost&&now<LastGpuRoom+5.5?FMath::Min(120,WantedScale+20):WantedScale;
 if(MeanGPU>target*.93&&ActiveScale>lower){
  SetScreenRatio(FMath::Max(lower,int(ActiveScale)-(MeanGPU>target*1.3?9:5)));
 }else if(ActiveScale>upper){
  SetScreenRatio(upper);
 }else if(ActiveScale>WantedScale&&MeanGPU>target*.8){
  SetScreenRatio(FMath::Max(WantedScale,int(ActiveScale)-5));
 }else if(ActiveScale<WantedScale&&MeanGPU<target*.71){
  SetScreenRatio(FMath::Min(WantedScale,int(ActiveScale)+3));
 }else if(ActiveScale>=WantedScale&&ActiveScale<upper&&MeanGPU<target*.64){
  int desired=FMath::Min(upper,int(ActiveScale)+5);
  double expected=MeanGPU*FMath::Square(desired/ActiveScale);
  if(expected<target*.78)SetScreenRatio(desired);
 }
}
void FTableau::Power(bool force){
 if(!Playing)return;
 double now=FPlatformTime::Seconds();
 if(!force&&PowerPoll>now)return;
 PowerPoll=now+2.;
 bool mobile=OnBattery;
#if PLATFORM_WINDOWS
 SYSTEM_POWER_STATUS line{};
 if(::GetSystemPowerStatus(&line)){
  if(line.ACLineStatus!=255)mobile=line.ACLineStatus==0;
  BatteryPercent=line.BatteryLifePercent<=100?line.BatteryLifePercent:-1;
 }
#else
 mobile=FPlatformMisc::IsRunningOnBattery();
 BatteryPercent=FPlatformMisc::GetBatteryLevel();
#endif
 bool changed=OnBattery!=mobile;OnBattery=mobile;
 if(force||changed)UE_LOG(LogTemp,Display,TEXT("POWER battery=%d percent=%d"),int(OnBattery),BatteryPercent);
 if(changed&&!force&&Opt.Energy==1)Apply(false,false);
}
void FTableau::Apply(bool screen,bool persist){
 using namespace SLSettings;
 FPreferences p=Opt;
 Eco=(Playing||TestMode)&&(p.Energy==2||(p.Energy==1&&OnBattery));
 // All energy overrides are temporary. Keep the user's chosen values intact.
 if(Eco){
  p.Scale=FMath::Min(p.Scale,4);p.Limit=FMath::Min(p.Limit,2);
  p.Physics=FMath::Min(p.Physics,1);p.Shadow=FMath::Min(p.Shadow,1);
  p.Effects=FMath::Min(p.Effects,1);p.AO=0;p.AA=FMath::Min(p.AA,2);
  p.Quality=FMath::Min(p.Quality,2);
 }
 LiveCap=Caps[p.Limit];Standby=false;LastInteraction=FPlatformTime::Seconds();
 constexpr int bodies[]={136,235,370,570,900},sparks[]={39,86,145,221,310};
 constexpr int shadow[]={0,2,3,4,5},atlas[]={512,512,1024,1536,2560};
 constexpr int cascade[]={0,1,2,3,3},bloom[]={0,1,2,3,4};
 constexpr int rest[]={1540,2900,4450,7150,10600};RestBudget=rest[p.Physics];
 BodyCeiling=MaxBodies=bodies[p.Physics];MaxSparks=sparks[p.Effects];Detail=p.Physics;Quality=p.Quality==6?p.Physics+1:p.Quality;Extra=p.Effects;QuietFlash=p.Reduced!=0;
 Volume=p.Volume*.1f;
 if(Opt.Monitor)LastMonitor=Opt.Monitor;
 if(Playing||TestMode||Timed){
  LastGpuRoom=-20.;WantedScale=RenderScale[p.Scale];SetScreenRatio(WantedScale);
  Set(TEXT("t.MaxFPS"),TestMode?0:Menu?30:Caps[p.Limit]);Set(TEXT("r.VSync"),TestMode?0:p.Sync);
  Set(TEXT("r.ShadowQuality"),shadow[p.Shadow]);Set(TEXT("r.Shadow.MaxCSMResolution"),atlas[p.Shadow]);
  Set(TEXT("r.Shadow.CSM.MaxCascades"),cascade[p.Shadow]);Set(TEXT("r.AntiAliasingMethod"),FMath::Min(2,p.AA));
  Set(TEXT("r.TemporalAA.Quality"),p.AA==3?2:1);Set(TEXT("r.PostProcessAAQuality"),p.AA==3?6:p.AA==2?4:p.AA?2:0);
  Set(TEXT("r.TemporalAA.Upsampling"),1);Set(TEXT("r.BloomQuality"),bloom[p.Effects]);Set(TEXT("r.AmbientOcclusionLevels"),p.AO);
  Set(TEXT("r.Tonemapper.Sharpen"),.10f*p.Sharp);
  Set(TEXT("r.MaxAnisotropy"),p.Quality>=4?8:4);
  AdaptAt=FPlatformTime::Seconds()+1.55;
 }
 if(Playing&&screen&&GEngine){
  if(auto* gu=GEngine->GetGameUserSettings()){
   gu->SetFullscreenMode(p.Window==1?EWindowMode::WindowedFullscreen:p.Window==2?EWindowMode::Fullscreen:EWindowMode::Windowed);
   gu->SetScreenResolution(p.Window==1?Outputs.Last():Outputs[p.Output]);
   gu->ApplyResolutionSettings(false);
  }
 }
 if(persist)SavePrefs();
 UE_LOG(LogTemp,Display,TEXT("OPTIONS preset=%d output=%d mode=%d scale=%d fps=%d budget=%d effects=%d reduced=%d monitor=%d eco=%d"),
 p.Quality,p.Output,p.Window,WantedScale,Caps[p.Limit],MaxBodies,Extra,int(QuietFlash),p.Monitor,int(Eco));
}

void FTableau::SetupPanel(){
 TestMode=Verify&&FParse::Param(FCommandLine::Get(),TEXT("UITest"));
 Playing=!Demo&&!FParse::Param(FCommandLine::Get(),TEXT("ControlTest"));
 Outputs={{960,540},{1280,720},{1366,768},{1440,810},{1600,900},{1680,1050},{1920,1080},{1920,1200},{2160,1440},{2304,1296},{2560,1440},{2560,1600},{2880,1620},{3200,1800},{3440,1440},{3840,2160}};
 FDisplayMetrics m;FDisplayMetrics::RebuildDisplayMetrics(m);
 FIntPoint desktop(FMath::Max(960,m.PrimaryDisplayWidth),FMath::Max(540,m.PrimaryDisplayHeight));
 DetectModes(desktop);
 PreferencesFile=FPaths::ProjectSavedDir()/TEXT("Sandbox7.prefs");
 if(Playing){
  LoadPrefs();
  int quick=Option(TEXT("Look="),-1);
  if(quick>=0){Preset(Opt,quick);if(quick<=2){Opt.Window=0;Opt.Output=MatchMode(FIntPoint(1280,720),0);Opt.Adapt=1;Opt.Limit=2;}}
  if(quick>=4){Opt.Window=1;Opt.Output=Outputs.Num()-1;}
  if(FParse::Param(FCommandLine::Get(),TEXT("SafeView"))){Opt=FPreferences();Preset(Opt,1);Opt.Output=MatchMode(FIntPoint(1280,720),0);}
  if(FParse::Param(FCommandLine::Get(),TEXT("Eco")))Opt.Energy=2;
  if(FParse::Param(FCommandLine::Get(),TEXT("Perf")))Opt.Monitor=2;
  if(FParse::Param(FCommandLine::Get(),TEXT("FavorGPU")))Opt.Adapt=2;
 }else if(Verify&&FParse::Param(FCommandLine::Get(),TEXT("Detail")))Preset(Opt,5);
 if(Timed){
  Preset(Opt,Option(TEXT("Grade="),5));
  Opt.Limit=FMath::Clamp(Option(TEXT("CapIndex="),9),0,9);
  Opt.Adapt=FParse::Param(FCommandLine::Get(),TEXT("FavorGPU"))?2:FParse::Param(FCommandLine::Get(),TEXT("MeasureAdaptive"))?1:0;
  Opt.Monitor=FParse::Param(FCommandLine::Get(),TEXT("Perf"))?2:0;
 }
 Power(true);if(!Series)Apply(Playing,false);
 Edit=Before=Opt;
 if(Series&&ShotID!=12)return;
 TArray<uint8> png;FString atlas;
 if(!FFileHelper::LoadFileToArray(png,*Media(TEXT("panel.png")))||!FFileHelper::LoadFileToString(atlas,*Media(TEXT("panel.tsv"))))return;
 auto& im=FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
 auto decoder=im.CreateImageWrapper(EImageFormat::PNG);TArray64<uint8> raw;
 if(!decoder->SetCompressed(png.GetData(),png.Num())||!decoder->GetRaw(ERGBFormat::BGRA,8,raw))return;
 FontPage=UTexture2D::CreateTransient(decoder->GetWidth(),decoder->GetHeight(),PF_B8G8R8A8,NAME_None,TConstArrayView64<uint8>(raw.GetData(),raw.Num()));
 if(!FontPage)return;
 Owner->SceneResources.Add(FontPage);FontPage->SRGB=true;FontPage->Filter=TF_Bilinear;FontPage->NeverStream=true;FontPage->UpdateResource();
 TArray<FString> lines;atlas.ParseIntoArrayLines(lines);
 for(auto& line:lines){
  TArray<FString> s;line.ParseIntoArray(s,TEXT("\t"),false);
  if(s.Num()!=5)continue;
  int x=FCString::Atoi(*s[1]),y=FCString::Atoi(*s[2]);
  Glyphs.Add(s[0],FIntRect(x,y,x+FCString::Atoi(*s[3]),y+FCString::Atoi(*s[4])));
 }
 UIReady=Glyphs.Num()>90;
 UE_LOG(LogTemp,Display,TEXT("INTERFACE %d %dx%d choices=%d"),Glyphs.Num(),desktop.X,desktop.Y,Outputs.Num());
}
void FTableau::OpenPanel(bool opened){
 Left=Right=Dragged=false;Buttons.Reset();Menu=opened;ExitPrompt=Confirm=false;
 Edit=Opt;PanelAt=FPlatformTime::Seconds();
 if(MouseLook())BindPointer();
 if(Playing){
  UGameplayStatics::SetGamePaused(World,opened);
  Standby=false;LastInteraction=FPlatformTime::Seconds();
  SLSettings::Set(TEXT("t.MaxFPS"),opened?30:LiveCap);
 }
 if(!opened){LastReal=0.;Samples.Reset();UpdateAt=0.;}
 UE_LOG(LogTemp,Display,TEXT("MENU open=%d paused=%d"),int(Menu),int(UGameplayStatics::IsGamePaused(World)));
}
void FTableau::AcceptScreen(bool keep){
 if(!keep){Opt=Before;Apply(true,false);}
 else SavePrefs();
 UE_LOG(LogTemp,Display,TEXT("SCREEN_CONFIRMED kept=%d"),int(keep));
 Confirm=false;OpenPanel(!keep);
}
void FTableau::Adjust(int key,int amount){
 if(key<0||key>=int(UE_ARRAY_COUNT(SLSettings::Values)))return;
 if(key==2&&Edit.Window==1)return;
 int& n=SLSettings::Value(Edit,key);
 int top=MaxOption(key);
 if(n>top)n=amount>0?0:top;else n=(n+amount+top+1)%(top+1);
 if(key==1&&n!=1)Edit.Output=MatchMode(Outputs[Edit.Output],n);
 if(key==2)for(int i=0;i<=top&&!Available(n,Edit.Window);i++)n=(n+amount+top+1)%(top+1);
 if(key==0)Preset(Edit,n);
 if(key==3||(key>=7&&key<=12))Edit.Quality=6;
 FocusRow=key-MenuTab*7;Navigating=1;
}
bool FTableau::PanelKey(FKey key,bool press){
 if(!UIReady||Series||(Demo&&!TestMode&&!WalkTest))return false;
 auto hover=[&]()->const FMenuRect*{return Buttons.FindByPredicate([&](const FMenuRect& r){return r.Hit(Mouse);});};
 if(key==EKeys::F3&&press&&!Confirm&&!ExitPrompt){
  Opt.Monitor=Opt.Monitor?0:LastMonitor;Edit.Monitor=Opt.Monitor;SavePrefs();
  UE_LOG(LogTemp,Display,TEXT("MONITOR mode=%d"),Opt.Monitor);return true;
 }
 if(key==EKeys::Escape&&press){
  if(Confirm)AcceptScreen(false);else if(ExitPrompt)ExitPrompt=false;else OpenPanel(!Menu);
  return true;
 }
 bool click=key==EKeys::LeftMouseButton;
 if(click&&!press&&SwallowClick){SwallowClick=false;Left=false;return true;}
 if(!Menu){
  if(!click||!press||MouseLook())return false;
  const FMenuRect* rect=hover();if(!rect)return false;
  int id=rect->Key;SwallowClick=true;
  if(id==112)SelectMode(rect->Action);
  if(id==113)Size=FMath::Clamp(rect->Action,0,2);
  if(id==114)CycleMode(1);
  if(id==115)SetWalking(true);
  if(id==117)ToggleFlight();
  if(id==100)OpenPanel(true);
  else if(id==101)PanelKey(EKeys::F3,true);
  else if(id==102&&Infinite)EndStorm();
  return true;
 }
 if(!press)return true;
 int id=-1,action=0;
 if(click){
  SwallowClick=true;
  if(auto* r=hover()){id=r->Key;action=r->Action;}
 }else if(key==EKeys::Enter)id=Confirm?109:ExitPrompt?111:106;
 else if(key==EKeys::Tab&&!Confirm&&!ExitPrompt){id=103;action=(MenuTab+1)%4;}
 else if(!Confirm&&!ExitPrompt){
  if(MenuTab==3)return true;
  int rows=7;
  if(key==EKeys::Up||key==EKeys::Down){FocusRow=(FocusRow+rows+(key==EKeys::Down?1:-1))%rows;Navigating=1;}
  if(key==EKeys::Left||key==EKeys::Right)Adjust(MenuTab*7+FocusRow,key==EKeys::Left?-1:1);
  if(key==EKeys::MouseScrollDown||key==EKeys::MouseScrollUp){
   if(auto* r=hover())if(r->Key>=0&&r->Key<int(UE_ARRAY_COUNT(SLSettings::Values)))Adjust(r->Key,key==EKeys::MouseScrollUp?1:-1);
  }
 }
 if(Confirm){if(id==109||id==110)AcceptScreen(id==109);return true;}
 if(ExitPrompt){
  if(id==111&&!TestMode)UKismetSystemLibrary::QuitGame(World,PC,EQuitPreference::Quit,false);
  if(id==110)ExitPrompt=false;
  return true;
 }
 if(id>=0&&id<int(UE_ARRAY_COUNT(SLSettings::Values)))Adjust(id,action);
 if(id==103){MenuTab=action;FocusRow=0;Navigating=0;}
 if(id==104)OpenPanel(false);
 if(id==105){Edit=FPreferences();Edit.Output=DefaultOutput;}
 if(id==106){
  bool display=Opt.Window!=Edit.Window||(Edit.Window!=1&&Opt.Output!=Edit.Output);
  Before=Opt;Opt=Edit;Apply(display,!display);
  if(display){Confirm=true;AskUntil=FPlatformTime::Seconds()+15.;}
  else OpenPanel(false);
 }
 if(id==107)ExitPrompt=true;
 if(id==116&&action>=0&&action<3){
  // Switching view leaves the draft intact. Apply, resume, or press Esc.
  SetPerspective(static_cast<EPerspective>(action));
 }
 return true;
}
