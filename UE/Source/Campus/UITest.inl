void FTableau::UITest(){
 static int passed=0,total=0;
 auto ok=[&](bool v,const TCHAR* name){total++;passed+=int(v);UE_LOG(LogTemp,Display,TEXT("UI_TEST %s result=%d"),name,int(v));};
 auto key=[&](FKey k){Key(k,IE_Pressed);Key(k,IE_Released);};
 auto click=[&](int id,int action=0){
  auto btn=Buttons.FindByPredicate([&](auto& p){return p.Key==id&&p.Action==action;});
  if(!btn){ok(false,TEXT("missing_hitbox"));return;}
  Mouse=(btn->Low+btn->High)*.5;key(EKeys::LeftMouseButton);
 };
 switch(Frame){
 case 6:ok(UIReady,TEXT("atlas"));break;
 case 4:click(112,1);ok(Mode==1&&Shot==0,TEXT("pick_missile"));break;
 case 7:click(112,3);ok(Mode==3&&Wide&&Shot==0,TEXT("pick_giant"));break;
 case 10:click(113,2);ok(Size==2&&Shot==0,TEXT("range3"));break;
 case 12:click(112,2);ok(Mode==2&&!Infinite,TEXT("pick_global"));break;
 case 15:click(114);ok(Mode==0&&!Wide,TEXT("cycle_back"));break;
 case 17:click(113,1);break;
 case 30:click(100);ok(Menu,TEXT("open"));break;
 case 36:click(6,1);ok(Edit.Adapt==2&&Opt.Adapt==1,TEXT("gpu_switch"));break;
 case 72:click(0,1);ok(Edit.Quality==4&&Opt.Quality==3,TEXT("draft"));break;
 case 74:click(103,1);ok(MenuTab==1,TEXT("quality_tab"));break;

 case 100:click(7,-1);ok(Edit.Quality==6&&Edit.Shadow==2,TEXT("custom"));break;
 case 108:click(13,1);break;
 case 154:click(103,2);break;
 case 160:click(14,-1);ok(Edit.Monitor==2,TEXT("detail"));break;
 case 170:click(15,1);break;
 case 174:click(18,1);ok(Edit.Energy==2,TEXT("eco_setting"));break;
 case 215:ok(Opt.Adapt==2&&ActiveScale<=75.,TEXT("no_battery_oversampling"));ok(Eco&&MaxBodies==235&&WantedScale==75&&Opt.Physics==3,TEXT("eco_override"));break;
 case 180:click(19,1);click(20,1);ok(Edit.GuideMode==2&&Edit.MouseSpeed==6,TEXT("hud_settings"));break;
 case 183:click(103,3);ok(MenuTab==3,TEXT("guide"));break;
 case 213:click(106);ok(!Menu&&Opt.Invert==1&&QuietFlash,TEXT("apply"));break;
 case 239:key(EKeys::B);break;
 case 327:ok(!ShaderGrains||(GpuEmitted>0&&Chips.IsEmpty()),TEXT("gpu_particles"));key(EKeys::B);key(EKeys::F3);ok(!Opt.Monitor,TEXT("hide"));break;
 case 344:key(EKeys::F3);key(EKeys::Escape);break;
 case 348:click(103,0);break;
 case 356:click(2,1);break;
 case 360:click(106);ok(Confirm&&Opt.Output==5,TEXT("confirm"));break;
 case 446:click(110);ok(!Confirm&&Opt.Output==4&&Menu,TEXT("restore"));break;
 case 460:click(107);break;
 case 501:click(110);break;
 case 512:click(105);click(106);ok(!Menu&&!Opt.Invert&&!Opt.Monitor&&!Eco,TEXT("defaults"));break;
 case 524:key(EKeys::F3);break;
 case 615:ok(!Infinite&&StormDone>0&&StormDone==Hits,TEXT("no_shot_leak"));
  RecordQA(FString::Printf(TEXT("UI_FINISHED %d / %d grains=%d mist=%d"),passed,total,int(ShaderGrains),int(GpuMist)));
  UE_LOG(LogTemp,Display,TEXT("UI_FINISHED %d / %d"),passed,total);
  FPlatformMisc::RequestExit(false);break;
 default:break;
 }
}
