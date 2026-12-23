// Full-table arcade effect. All positions are derived from the display plane.
// A shuffled pass visits each visual cell once, then starts a new one.
void FTableau::NewLap(){
 Wave.Reset();Lap++;
 const FBox& board=Houses[12].Bounds;
 V min=board.Min,max=board.Max;
 const int across=9,depth=6;
 for(int r=0;r<depth;r++)for(int j=0;j<across;j++){
  double u=(r+StormRandom.FRandRange(.11f,.89f))/depth;
  double v=(j+StormRandom.FRandRange(.11f,.89f))/across;
  Wave.Add({V(FMath::Lerp(min.X,max.X,u),FMath::Lerp(min.Y,max.Y,v),0.),0.,0.});
 }
 for(int i=Wave.Num()-1;i>0;i--)Wave.Swap(i,StormRandom.RandRange(0,i));
 if(Lap==1){
  int k=0;double score=1.e19;
  for(int i=0;i<Wave.Num();i++){
   double d=V::DistSquaredXY(Wave[i].Aim,board.GetCenter());
   if(d<score){k=i;score=d;}
  }
  Wave.Swap(0,k);
 }
 Cells=Wave.Num();Steps=0;
 UE_LOG(LogTemp,Display,TEXT("GLOBAL_PASS lap=%d cells=%d"),Lap,Cells);
}
void FTableau::EndStorm(){
 Infinite=false;Wave.Reset();TestSeries=false;
 for(auto& fx:Bursts)if(fx.Auto&&!fx.Cut&&fx.Start>=Time){
  fx.Cut=true;fx.Start=-90.;fx.Slug->SetVisibility(false);fx.Flash->SetIntensity(0.f);
  fx.Sheets.Hide();for(auto& p:fx.Puffs)if(p.Card)p.Card->SetVisibility(false);
  fx.StopSound();
 }
 UE_LOG(LogTemp,Display,TEXT("GLOBAL_STOP frame=%d sent=%d done=%d laps=%d"),Frame,StormSent,StormDone,Lap);
}
void FTableau::StartWave(const FTarget& spot){
 if(Infinite){EndStorm();return;}
 if(Verify&&FParse::Param(FCommandLine::Get(),TEXT("Settle"))){TestSeries=true;StartTestSequence(spot);return;}
 Lap=0;StormTotal=StormSent=StormDone=0;Infinite=true;NewLap();NextWave=Time;
 UE_LOG(LogTemp,Display,TEXT("GLOBAL_START frame=%d"),Frame);
}
// The original global mode keeps ID 2 for recorded shots. The three
// individual choices are neighbours both in the HUD and when cycling.
void FTableau::SelectMode(int number){
 Mode=FMath::Clamp(number,0,3);Wide=Mode!=0;
 UE_LOG(LogTemp,Display,TEXT("MODE %s"),Mode==3?TEXT("GIANT"):Mode==2?TEXT("SWEEP"):Wide?TEXT("MISSILE"):TEXT("SHELL"));
}
void FTableau::CycleMode(int direction){
 static constexpr int order[]={0,1,3,2};
 int index=Mode>1?5-Mode:Mode;
 SelectMode(order[(index+4+direction)%4]);
}
void FTableau::GrandEffect(FTarget spot){
 spot.Giant=true;spot.Crown=true;spot.Wide=true;spot.Grade=Size;
 spot.Radius=Size==0?2490.:Size==1?3610.:4920.;
 Fire(spot);
}
void FTableau::ClickAt(const FTarget& spot){
 if(Mode==2)StartWave(spot);
 else if(Mode==3)GrandEffect(spot);
 else Fire(spot);
}
void FTableau::WaveStep(){
 if(!Infinite&&!TestSeries)return;
 if(TestSeries){if(Wave.IsEmpty()||Time<Wave[0].Due)return;}
 else{
  if(Time<NextWave)return;
  if(Wave.IsEmpty())NewLap();
 }
 FWaveMark sample=Wave[0];Wave.RemoveAt(0,1,EAllowShrinking::No);
 FTarget at;
 if(Ray(sample.Aim+V(0,0,8200.),V(0,0,-1),at)){
  at.Wide=true;
  if(TestSeries)at.Radius=sample.Radius;
  else{
   at.Radius=(Size==0?770.:Size==1?1240.:1750.)*StormRandom.FRandRange(.84f,1.09f);
   if(StormTotal%38==0){at.Crown=true;at.Radius*=1.12;}
   Steps++;StormTotal++;StormSent++;
  }
  Injecting=Infinite;Fire(at);Injecting=false;
 }
 if(TestSeries){if(Wave.IsEmpty())TestSeries=false;}
 else{
  double load=FMath::Max(double(Pending.Num())/130.,double(Debris.Num())/MaxBodies);
  NextWave=Time+.235+FMath::Clamp(load-.63,0.,1.6)*.158;
  if(Steps==Cells)UE_LOG(LogTemp,Display,TEXT("GLOBAL_FULL lap=%d visits=%d total=%d"),Lap,Steps,StormTotal);
 }
}
