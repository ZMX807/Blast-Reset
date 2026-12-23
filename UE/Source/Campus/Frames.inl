// Main loop and UI timing. Real frame times stay separate from film time.
void FTableau::Monitor(double now){
 if(LastReal>0.){
  double delta=(now-LastReal)*1000.;
  if(delta>.15&&delta<5000.){
   FFluidSample item;
   item.RealSeconds=delta;
   item.Game=FPlatformTime::ToMilliseconds(GGameThreadTime);
   item.Render=FPlatformTime::ToMilliseconds(GRenderThreadTime);
   item.Gpu=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
   item.Script=SpikeMs;item.Physics=LastPhysics;item.Carve=LastCarve;
   LastCarve=0.;
   if(Samples.Num()>=240)Samples.RemoveAt(0,1,EAllowShrinking::No);
   Samples.Add(item);
   if(delta>33.4)SlowCount++;
  }
 }
 LastReal=Real=now;
 if(now<UpdateAt||Samples.IsEmpty())return;UpdateAt=now+.255;
 double wall=0.,game=0.,rendering=0.,gpu=0.,logic=0.,sim=0.;
 TArray<double,TInlineAllocator<240>> times;
 for(int j=Samples.Num()-1;j>=0&&wall<1000.;j--){
  const auto& item=Samples[j];
  wall+=item.RealSeconds;game+=item.Game;rendering+=item.Render;gpu+=item.Gpu;logic+=item.Script;sim+=item.Physics;
  times.Add(item.RealSeconds);
 }
 int n=times.Num();if(!n)return;
 times.Sort();MeanFps=1000.*n/FMath::Max(.1,wall);int slowest=FMath::Max(1,FMath::CeilToInt(n*.01));
 double worst=0.;for(int j=n-slowest;j<n;j++)worst+=times[j];
 LowFps=1000.*slowest/FMath::Max(.1,worst);
 MeanGT=game/n;MeanRT=rendering/n;MeanGPU=gpu/n;MeanScript=logic/n;MeanSim=sim/n;
 UsedRam=FPlatformMemory::GetStats().UsedPhysical/1048576.;
}
void FTableau::Profile(){
 if(Samples.IsEmpty())return;
 double wall=0.,gt=0.,rt=0.,gpu=0.,game=0.,dig=0.,sim=0.,peak=0.;
 TArray<double> times;
 for(const auto& item:Samples){
  wall+=item.RealSeconds;gt+=item.Game;rt+=item.Render;gpu+=item.Gpu;game+=item.Script;dig+=item.Carve;sim+=item.Physics;peak=FMath::Max(peak,item.Carve);
  times.Add(item.RealSeconds);
 }
 times.Sort();int n=times.Num();
 UE_LOG(LogTemp,Display,TEXT("PERF tick=%d samples=%d fps=%.2f p50=%.2f p95=%.2f p99=%.2f gt=%.2f rt=%.2f gpu=%.2f tickMs=%.2f sim=%.2f carve=%.2f peak=%.2f active=%d packed=%d bins=%d restored=%d lod=%d joined=%d MB=%.1f"),
 Frame,n,1000.*n/FMath::Max(.1,wall),times[n/2],times[int(n*.95)],times[int(n*.99)],gt/n,rt/n,gpu/n,game/n,sim/n,dig/n,peak,Debris.Num(),Stock.Num(),Piles.Num(),RecoveredFromStock,LODCount,Clustered,UsedRam);
}
