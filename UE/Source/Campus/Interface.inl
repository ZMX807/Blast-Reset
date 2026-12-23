// Canvas text is sampled from a single high-resolution sprite sheet.
// The canvas stays at output resolution, independent of screen percentage.
namespace SLHUD{
static C Color(uint32 rgb,float opacity=1.f){
 C q=C::FromSRGBColor(FColor((rgb>>16)&255,(rgb>>8)&255,rgb&255));q.A=opacity;return q;
}
struct Brush{
 FTableau& state;ATableauHUD* hud;
 float x0,y0,s,tx,ty;
 const C ink=Color(0xf2f6f4),dim=Color(0x9fb4c1),aqua=Color(0x8be5cd),gold=Color(0xffba82),charcoal=Color(0x10222a),base=Color(0x101c25),hover=Color(0x2b4250),well=Color(0x1e303c),line=Color(0x304451);
 Brush(FTableau& st,ATableauHUD* h,float x,float y,float sc):state(st),hud(h),x0(x),y0(y),s(sc),tx(1.f/st.FontPage->GetSizeX()),ty(1.f/st.FontPage->GetSizeY()){}
 float X(float v)const{return FMath::RoundToFloat(x0+v*s);}
 float Y(float v)const{return FMath::RoundToFloat(y0+v*s);}
 void sprite(float x,float y,float w,float h,float u,float v,float uw,float vh,C tint){
  hud->DrawTexture(state.FontPage,X(x),Y(y),X(x+w)-X(x),Y(y+h)-Y(y),u*tx,v*ty,uw*tx,vh*ty,tint);
 }
 void rect(float x,float y,float w,float h,C tint){
  hud->DrawRect(tint,X(x),Y(y),FMath::Max(1.f,X(x+w)-X(x)),FMath::Max(1.f,Y(y+h)-Y(y)));
 }
 void stroke(float x,float y,float u,float v,C c,float width=1){
  hud->DrawLine(X(x),Y(y),X(u),Y(v),c,FMath::Max(1.f,width*s));
 }
 void box(float x,float y,float w,float h,C color,float radius=10.f){
  float r=FMath::Min3(w*.5f,h*.5f,radius);if(r<1){rect(x,y,w,h,color);return;}
  const float us[]={2,34,98,130},xx[]={0,r,w-r,w},yy[]={0,r,h-r,h};
  for(int i=0;i<3;i++)for(int j=0;j<3;j++)if(xx[i+1]>xx[i]&&yy[j+1]>yy[j])
   sprite(x+xx[i],y+yy[j],xx[i+1]-xx[i],yy[j+1]-yy[j],us[i],us[j],us[i+1]-us[i],us[j+1]-us[j],color);
 }
 void text(const FString& t,float x,float y,float size,C c,float align=0.f){
  if(auto* g=state.Glyphs.Find(t)){
   float ratio=size/54.f,w=g->Width()*ratio,h=g->Height()*ratio;
   sprite(x-w*align,y-h*.5f,w,h,g->Min.X,g->Min.Y,g->Width(),g->Height(),c);
  }else{
   float ratio=size/55.f,adv=size*.608f;x-=t.Len()*adv*align;
   for(int i=0;i<t.Len();i++){
    if(t[i]!=TCHAR(' ')){
     FString code=TEXT("#");code.AppendChar(t[i]);
     if(auto* n=state.Glyphs.Find(code)){
      auto w=n->Width()*ratio,h=n->Height()*ratio;
      sprite(x+(adv-w)*.5f,y-h*.5f,w,h,n->Min.X,n->Min.Y,n->Width(),n->Height(),c);
     }
    }
    x+=adv;
   }
  }
 }
 bool zone(int id,int action,float x,float y,float w,float h){
  FMenuRect q{id,action,{X(x),Y(y)},{X(x+w),Y(y+h)}};
  if(id>=0)state.Buttons.Add(q);
  return q.Hit(state.Mouse);
 }
 void button(int id,const TCHAR* title,float x,float y,float w,float h,int kind=0,int action=0,float size=17.f){
  bool on=zone(id,action,x,y,w,h);
  C fill=kind==1?(on?Color(0xb0f4dc):aqua):kind==2?(on?Color(0xf68b72):Color(0x3b2d31)):(on?hover:well);
  box(x,y,w,h,fill,10);
  text(title,x+w*.5f,y+h*.5f-1,size,kind==1?charcoal:kind==2?on?charcoal:Color(0xff9e8b):ink,.5f);
 }
 void icon(float x,float y,int dir,C tint){
  stroke(x-3.7f*dir,y-6.f,x+2.8f*dir,y,tint,2);
  stroke(x-3.7f*dir,y+6.f,x+2.8f*dir,y,tint,2);
 }
};
}
void FTableau::DrawUI(ATableauHUD* hud,int w,int h){
 using namespace SLHUD;
 Buttons.Reset();
 if(!UIReady||w<16||h<16)return;
 if(!Menu){
  float s=FMath::Max(.69f,FMath::Min(h/940.f,w/1360.f));
  float m=FMath::Max(14,h/42);
  Brush a(*this,hud,w-m-288*s,m,s);
  if(!Hidden&&!Series&&!MouseLook()){
   // Four directly selectable tiles. Keep the three point effects side by
   // side, with a separate toggle for continuous playback on the right.
   float fit=FMath::Min(s*.875f,(w-2*m-24.f)/1020.f);
   fit=FMath::Max(.34f,fit);
   Brush modes(*this,hud,m,m,fit);
   const int ids[]={0,1,3,2};
   const TCHAR* names[]={TEXT("炮弹"),TEXT("导弹"),TEXT("核弹"),TEXT("全图")};
   const C accents[]={modes.aqua,modes.gold,Color(0xff8e72),Color(0xaed1ff)};
   modes.box(0,0,548,56,Color(0x101d25,.96f),12);
   bool tab=modes.zone(114,0,7,8,52,40);
   modes.box(7,8,52,40,tab?modes.hover:modes.well,7);
   modes.text(TEXT("Tab"),33,27,18,modes.ink,.5f);
   for(int j=0;j<4;j++){
    const int id=ids[j];float left=65+77*j;
    const bool active=Mode==id,over=modes.zone(112,id,left,7,72,42);
    if(active||over)modes.box(left,7,72,42,active?accents[j]:modes.hover,8);
    modes.text(names[j],left+36,27,20,active?modes.charcoal:accents[j],.5f);
   }
   modes.rect(378,12,1,32,modes.line);modes.text(TEXT("范围"),409,27,16,modes.dim,.5f);
   const C hue=accents[Mode>1?5-Mode:Mode];
   for(int i=0;i<3;i++){
    float left=437+35*i;
    bool over=modes.zone(113,i,left,9,32,38);
    modes.box(left,10,32,36,Size==i?hue:over?modes.hover:modes.well,7);
    modes.text(FString::FromInt(i+1),left+16,27,20,Size==i?modes.charcoal:modes.ink,.5f);
   }
   ModeRect=FVector2D(m+548*fit,m+56*fit);
   if(Infinite){
    modes.rect(2,59,544,4,modes.well);
    modes.rect(2,59,544*Steps/float(FMath::Max(1,Cells)),4,accents[3]);
   }
   // No persistent diagnostics switch over the scene. The performance
   // setting lives with the other controls and F3 remains a quick toggle.
   // V and G remain usable with the entire HUD hidden.
   Brush tools(*this,hud,w-m-468*fit,m,fit);
   tools.box(0,0,468,55,Color(0x101d25,.935f),12);
   tools.box(13,12,91,31,Color(0x244547),7);
   tools.text(TEXT("上帝视角"),58,26,16,tools.aqua,.5f);
   const TCHAR* key[]={TEXT("V"),TEXT("G"),TEXT("ESC")};
   const TCHAR* target[]={TEXT("第一人称"),TEXT("自由视角"),TEXT("设置")};
   const int idsView[]={115,117,100};
   for(int k=0;k<3;k++){
    const float x=111.f+125.f*k;
    bool on=tools.zone(idsView[k],0,x,5,k==2?101:123,45);
    if(on)tools.box(x,6,k==2?100:122,43,tools.hover,8);
    tools.box(x+6,12,k==2?43:29,31,tools.well,6);
    tools.text(key[k],x+(k==2?27:20),26,15,tools.aqua,.5f);
    tools.text(target[k],x+(k==2?75:79),26,17,tools.ink,.5f);
   }
  }else if(MouseLook())ModeRect=FVector2D(m,m+41*s);
  if(Infinite&&!Hidden){
   Brush b(*this,hud,m,ModeRect.Y+14*s,s);
   bool on=b.zone(102,0,0,0,333,44);
   b.box(0,0,333,44,on?b.hover:Color(0x111c25,.945f),11);
   b.box(13,18,8,8,b.gold,4);b.text(TEXT("轮次"),32,21,16,b.dim);b.text(FString::FromInt(Lap),83,21,21,b.ink,.5f);
   b.text(FString::Printf(TEXT("%d / %d"),Steps,Cells),152,21,19,b.ink,.5f);
   b.box(209,6,118,32,b.gold,7);b.text(TEXT("按 B 停止"),268,21,16,b.charcoal,.5f);
  }

  if(Opt.Monitor>0&&!Series&&!Hidden){
   a.y0+=MouseLook()?0:58*s;
   bool detail=Opt.Monitor==2;
   a.box(0,0,288,detail?452:66,Color(0x0c1822,.94f),13);
   auto value=[&](double x,int prec){return x<=0.?FString(TEXT("--")):FString::Printf(TEXT("%.*f"),prec,x);};
   a.text(value(MeanFps,0),76,32,35,a.aqua,1);a.text(TEXT("FPS"),84,36,15,a.aqua);
   a.rect(134,17,1,32,a.line);a.text(value(LowFps,0),205,32,25,a.ink,1);a.text(TEXT("1% LOW"),212,35,13,a.dim);
   if(detail){
    a.box(15,66,258,64,Color(0x192c39),6);
    for(int j=1;j<=2;j++)a.rect(17,126-19*j,253,1,a.line);
    int n=FMath::Min(124,Samples.Num());
    for(int i=0;i<n;i++){
     double t=Samples[Samples.Num()-n+i].RealSeconds;
     float bh=FMath::Clamp(t*1.14,1.,56.);
     a.rect(20+2*(124-n+i),126-bh,1.65f,bh,t>33.5?Color(0xff8870):t>18.5?a.gold:a.aqua);
    }
    auto stat=[&](int row,const TCHAR* name,FString val,const TCHAR* unit=nullptr){
     float y=151+row*25+(row>=4?11:0)+(row>=8?11:0);
     a.text(name,17,y,15,a.dim);
     a.text(val,unit?235:269,y,18,a.ink,1);
     if(unit)a.text(unit,269,y,14,a.dim,1);
    };
    stat(0,TEXT("CPU 游戏"),value(MeanGT,2),TEXT("ms"));
    stat(1,TEXT("CPU 渲染"),value(MeanRT,2),TEXT("ms"));
    stat(2,TEXT("GPU"),value(PacingCounter()?0.:MeanGPU,2),TEXT("ms"));
    stat(3,TEXT("帧耗时"),value(1000./FMath::Max(.1,MeanFps),2),TEXT("ms"));a.rect(16,245,256,1,a.line);
    stat(4,TEXT("动态碎片"),FString::Printf(TEXT("%d / %d"),Debris.Num(),MaxBodies));
    stat(5,TEXT("落稳碎片"),FString::FromInt(Stock.Num()));
    stat(6,TEXT("物理更新"),value(MeanSim,2),TEXT("ms"));
    stat(7,TEXT("进程内存"),value(UsedRam,0),TEXT("MB"));a.rect(16,356,256,1,a.line);
    stat(8,TEXT("输出"),FString::Printf(TEXT("%d × %d"),w,h));
    stat(9,TEXT("渲染比例"),FString::Printf(TEXT("%.0f%%"),ActiveScale));
    stat(10,ShaderGrains?TEXT("GPU 飞屑"):TEXT("CPU 飞屑"),FString::FromInt(ShaderGrains?GrainCount:Chips.Num()));
    if(Eco)a.text(TEXT("ECO"),175,398,13,a.gold,.5);
    else if(Opt.Adapt==2)a.text(TEXT("GPU+"),178,398,13,a.aqua,.5);
    else if(Opt.Adapt)a.text(TEXT("AUTO"),181,398,12,a.aqua,.5);
   }
  }
  return;
 }
 float scale=FMath::Min(w/954.f,h/747.f);
 auto timeLeft=FMath::Clamp(FMath::CeilToInt(AskUntil-FPlatformTime::Seconds()),0,15);
 hud->DrawRect(Color(0x060f16,.636f),0,0,w,h);
 Brush b(*this,hud,(w-822.f*scale)/2.f,(h-678.f*scale)/2.f,scale);
 if(Confirm||ExitPrompt){
  b.box(126,202,570,272,Color(0x3f5664),19);
  b.box(127,203,568,270,b.base,18);
  b.text(Confirm?TEXT("显示设置已更改"):TEXT("退出当前游戏？"),411,264,29,b.ink,.5);
  if(Confirm){
   b.text(FString::FromInt(timeLeft),330,320,25,b.gold,1);
   b.text(TEXT("秒后恢复原设置"),337,320,19,b.dim);
   b.rect(173,354,476,3,b.line);b.rect(173,354,476*timeLeft/15.f,3,b.gold);
  }else b.text(TEXT("当前沙盘进度不会保存。"),411,321,20,b.dim,.5);
  b.button(110,Confirm?TEXT("还原"):TEXT("取消"),173,383,228,53);
  b.button(Confirm?109:111,Confirm?TEXT("保留设置"):TEXT("确认退出"),421,383,228,53,Confirm?1:2);
  return;
 }
 b.box(0,6,822,678,Color(0x040b11,.22f),21);
 b.box(0,0,822,678,Color(0x445862),21);b.box(1,1,820,676,Color(0x101d27,.995f),20);
 b.box(30,26,7,31,b.gold,3);
 b.text(TEXT("爆裂重构"),49,40,29,b.ink);
 b.text(TEXT("BLAST  /  RESET"),186,43,16,b.gold);
 if(BatteryPercent>=0){
  b.text(OnBattery?TEXT("电池"):TEXT("已接电"),406,40,15,b.dim);
  b.text(FString::Printf(TEXT("%d%%"),BatteryPercent),518,41,18,b.ink,1);
 }
 if(Eco)b.text(TEXT("ECO"),559,41,15,b.gold,.5f);
 b.box(598,22,116,38,Color(0x213442),9);b.rect(615,35,3,13,b.aqua);b.rect(621,35,3,13,b.aqua);
 b.text(TEXT("暂停中"),662,40,16,b.aqua,.5);
 bool close=b.zone(104,0,731,17,58,46);
 b.box(731,21,58,40,close?b.hover:b.well,9);
 b.stroke(754,35,766,47,b.ink,2);b.stroke(766,35,754,47,b.ink,2);
 b.box(30,79,762,50,Color(0x0b161f),11);
 const TCHAR* tabs[]={TEXT("显示"),TEXT("画质与物理"),TEXT("操作与声音"),TEXT("按键指南")};
 for(int k=0;k<4;k++){
  float x=34+k*189;
  bool hot=b.zone(103,k,x,83,187,42);
  if(k==MenuTab||hot)b.box(x,83,187,42,k==MenuTab?Color(0x2b4b50):b.well,8);
  b.text(tabs[k],x+94,103,18,k==MenuTab?b.aqua:hot?b.ink:b.dim,.5);
 }
 int rows=MenuTab==3?0:7;
 int current=FocusRow;
 for(int i=0;i<rows;i++){
  float y=145+i*55;
  bool hot=b.zone(-1,0,30,y,762,51);
  if(hot&&!Navigating)current=i;
 }
 for(int i=0;i<rows;i++){
  float y=145+i*55;
  int k=MenuTab*7+i;
  bool locked=k==2&&Edit.Window==1;
  if(i==current){b.box(30,y,762,51,Color(0x1c303c),9);b.box(30,y+11,4,29,b.aqua,2);}
  else if(i>0&&i!=current+1)b.rect(49,y-2,725,1,Color(0x233644));
  b.text(OptionName(k),51,y+24,18,locked?b.dim:b.ink);
  auto& p=Edit;
  if(k==0){
   for(int j=0;j<6;j++)b.box(255+j*28,y+21,23,8,p.Quality==6?b.line:p.Quality>=j?b.aqua:b.line,3);
  }else if(k==3||k==12||k==17||k==20||k==10||k==9||k==7||k==11){
   int amount=SLSettings::Get(p,k),max=MaxOption(k);
   for(int j=0;j<=max;j++){
    float step=164.f/(max+1);
    b.box(255+j*step,y+22,step-3,6,j<=amount?Color(0x72bcaf):b.line,3);
   }
  }
  if(k==2&&Edit.Output==Outputs.Num()-1&&!locked)b.text(TEXT("桌面分辨率"),255,y+25,14,b.dim);
  for(int d:{-1,1}){
   float x=d<0?466:728;
   bool hot=!locked&&b.zone(k,d,x-8,y,61,51);
   b.box(x,y+7,46,37,hot?b.hover:b.well,8);b.icon(x+23,y+25,d,locked?b.line:hot?b.aqua:b.ink);
  }
  if(!locked){b.zone(k,1,521,y,197,51);b.zone(k,1,30,y,426,51);}
  b.text(OptionText(k),620,y+24,19,locked?b.dim:k==0||i==current?b.aqua:b.ink,.5);
 }
 if(MenuTab==3){
  const TCHAR* top[]={TEXT("上帝视角"),TEXT("第一人称"),TEXT("自由视角")};
  const TCHAR* keys[][8]={
   {TEXT("左键"),TEXT("左拖"),TEXT("右拖"),TEXT("滚轮"),TEXT("Tab / Q"),TEXT("F"),TEXT("N"),TEXT("Home")},
   {TEXT("WASD"),TEXT("Shift"),TEXT("空格"),TEXT("按住空格"),TEXT("左键"),TEXT("右键"),TEXT("滚轮"),TEXT("Home")},
   {TEXT("WASD"),TEXT("空格"),TEXT("Ctrl"),TEXT("Shift"),TEXT("滚轮"),TEXT("左键"),TEXT("右键"),TEXT("Home")}};
  const TCHAR* labels[][8]={
   {TEXT("发射"),TEXT("旋转"),TEXT("平移"),TEXT("缩放"),TEXT("切换模式"),TEXT("聚焦"),TEXT("单次核弹"),TEXT("返回全景")},
   {TEXT("行走"),TEXT("按住冲刺"),TEXT("跳跃"),TEXT("攀爬翻越"),TEXT("发射火箭弹"),TEXT("按住瞄准"),TEXT("切换范围"),TEXT("返回起点")},
   {TEXT("飞行"),TEXT("上升"),TEXT("下降"),TEXT("加速"),TEXT("调节速度"),TEXT("发射"),TEXT("放大视野"),TEXT("返回空中")}};
  for(int col=0;col<3;col++){
   const float x=30+col*257;
   bool here=int(View)==col;
   b.box(x,144,248,331,Color(0x162834),12);
   b.text(top[col],x+15,169,19,here?b.aqua:b.ink);
   if(here)b.text(TEXT("当前视角"),x+232,170,14,b.aqua,1);
   b.rect(x+15,191,216,1,b.line);
   for(int row=0;row<8;row++){
    float y=213+row*34;
    b.box(x+15,y-13,84,26,b.line,6);
    b.text(keys[col][row],x+57,y-1,15,b.ink,.5f);
    b.text(labels[col][row],x+115,y-1,16,b.ink);
   }
  }
  const TCHAR* keys2[]={TEXT("V"),TEXT("G"),TEXT("B"),TEXT("R"),TEXT("H"),TEXT("F3")};
  const TCHAR* note[]={TEXT("切换视角"),TEXT("自由飞行"),TEXT("全图循环"),TEXT("复原沙盘"),TEXT("隐藏界面"),TEXT("性能监测")};
  for(int j=0;j<6;j++){
   float x=41+j*126;
   b.box(x,491,35,30,b.well,6);b.text(keys2[j],x+17,505,15,b.aqua,.5f);
   b.text(note[j],x+42,505,16,b.ink);
  }
  b.text(TEXT("面向墙壁按住空格可攀爬，松开下落。按 G 返回之前的视角。"),36,555,16,b.dim);
 }else b.text(SLSettings::Hints[MenuTab*7+current],36,555,16,b.dim);
 b.rect(32,582,758,1,b.line);
 b.button(107,TEXT("退出游戏"),31,601,96,51,2,0,16);
 b.button(105,TEXT("恢复默认"),136,601,99,51,0,0,16);
 b.box(244,601,294,51,Color(0x0b161f),10);
 const TCHAR* viewNames[]={TEXT("上帝视角"),TEXT("第一人称"),TEXT("自由视角")};
 for(int i=0;i<3;i++){
  const float x=248+i*96;
  bool hot=b.zone(116,i,x,605,94,43),active=int(View)==i;
  if(hot||active)b.box(x,605,94,43,active?Color(0x2b4b50):b.well,8);
  b.text(viewNames[i],x+47,625,16,active?b.aqua:hot?b.ink:b.dim,.5f);
 }
 b.button(104,TEXT("继续游戏"),547,601,109,51,0,0,16);
 b.button(106,TEXT("应用设置"),665,601,126,51,1);

}

void FTableau::Guide(ATableauHUD* hud,int w,int h){
 if(!UIReady||Hidden||Menu||!Opt.GuideMode||Series)return;
 const float k=Opt.GuideMode==2?1.f:float(smooth((GuideUntil-Time)*1.5));
 if(k<.005f)return;
 using namespace SLHUD;
 float scale=FMath::Min(w/905.f,FMath::Max(.74f,FMath::Min(h/1020.f,w/1620.f)));
 const TCHAR* orbit[]={TEXT("左拖旋转"),TEXT("右拖平移"),TEXT("滚轮缩放"),TEXT("左键发射"),TEXT("H  隐藏")};
 const TCHAR* walk[]={TEXT("WASD  移动"),TEXT("Shift  冲刺"),TEXT("空格  跳跃 / 攀爬"),TEXT("右键瞄准"),TEXT("左键发射"),TEXT("V  返回"),TEXT("Esc  设置")};
 const TCHAR* fly[]={TEXT("WASD  飞行"),TEXT("空格  上升"),TEXT("Ctrl  下降"),TEXT("Shift  加速"),TEXT("滚轮调速"),TEXT("G  返回"),TEXT("Esc  设置")};
 const float sizes[]={119,110,159,108,108,92,104};
 const float air[]={123,112,112,112,105,92,104};
 const int count=MouseLook()?7:5;
 float width=0.;
 for(int j=0;j<count;j++)width+=Flying()?air[j]:OnFoot()?sizes[j]:116.f;
 scale=FMath::Min(scale,(w-32.f)/width);
 Brush b(*this,hud,(w-width*scale)*.5f,h-58*scale,scale);
 b.box(0,0,width,39,Color(0x0b1922,k*.82f),11);
 float x=0;
 for(int j=0;j<count;j++){
  const float span=Flying()?air[j]:OnFoot()?sizes[j]:116.f;
  if(j)b.rect(x,12,1,15,Color(0x435765,k));
  b.text(Flying()?fly[j]:OnFoot()?walk[j]:orbit[j],x+span*.5f,18,15,Color(j==count-1?0xa4c2c7:0xe4eeef,k),.5f);
  x+=span;
 }
}
void FTableau::WalkHUD(ATableauHUD* hud,int w,int h){
 using namespace SLHUD;
 if(!UIReady||Menu||Hidden)return;
 float s=FMath::Max(.72f,FMath::Min(h/1000.f,w/1600.f));
 float margin=FMath::Max(14,h/42);
 Brush b(*this,hud,margin,margin,s);
 if(Flying()){
  const TCHAR* effect[]={TEXT("炮弹"),TEXT("导弹"),TEXT("全图"),TEXT("核弹")};
  b.box(0,0,315,42,Color(0x101d25,.90f),10);
  b.text(TEXT("自由视角"),15,20,17,b.aqua);
  for(int i=0;i<5;i++){
   const float height=5+3*i;
   b.box(97+i*13,28-height,9,height,i<=SpeedLevel?(FlightBoost>.4?b.gold:b.aqua):b.line,2);
  }
  b.rect(174,11,1,20,b.line);
  b.text(effect[Mode],190,20,16,b.ink);
  for(int j=0;j<3;j++)b.box(238+22*j,18,16,6,j<=Size?b.gold:b.line,3);
  Brush point(*this,hud,w*.5f,h*.5f,s);
  point.box(-4,-4,8,8,Color(0x071119,.74f),4);point.box(-2,-2,4,4,b.ink,2);
  Guide(hud,w,h);return;
 }
 b.box(0,0,252,42,Color(0x101d25,.88f),10);
 b.text(Mantling?TEXT("翻越中"):WallClimbing?TEXT("攀爬中"):SprintMix>.43?TEXT("冲刺中"):TEXT("第一人称"),15,20,17,b.aqua);
 b.rect(97,11,1,20,b.line);
 b.text(TEXT("火箭筒"),111,20,16,b.ink);
 for(int j=0;j<3;j++)b.box(175+23*j,18,17,6,j<=Size?b.gold:b.line,3);
 const float cooldown=float(sat((Time-WalkFired)/.6));
 if(cooldown<1.)b.rect(6,44,240*cooldown,2,b.aqua);
 Brush cursor(*this,hud,w*.5f,h*.5f,s);
 float gap=(WalkAim?5:9)+10*(1.-cooldown);
 for(float sign:{-1.f,1.f}){
  for(int pass=0;pass<2;pass++){
   C ink=pass?Color(0xfffdf6,.95f):Color(0x08111a,.68f);
   float size=pass?1.7f:3.6f;
   cursor.stroke(gap*sign,0,(gap+8)*sign,0,ink,size);
   cursor.stroke(0,gap*sign,0,(gap+8)*sign,ink,size);
  }
 }
 cursor.box(-2,-2,4,4,cooldown<1?b.gold:b.aqua,2);
 Guide(hud,w,h);
}
