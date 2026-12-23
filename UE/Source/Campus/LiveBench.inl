// A wall-clock benchmark for the local build. It does not force a fixed
// timestep or change saved preferences. All measurements exclude boot.
// CPU milliseconds here are user + kernel time accumulated across threads.
// Divide by the number of frames to compare costs at equal frame rates.
static double ProcessCPUTime(){
#if PLATFORM_WINDOWS
 FILETIME created{},exited{},kernel{},user{};
 if(::GetProcessTimes(::GetCurrentProcess(),&created,&exited,&kernel,&user)){
  auto stamp=[](const FILETIME& t){return (uint64(t.dwHighDateTime)<<32)|t.dwLowDateTime;};
  return double(stamp(kernel)+stamp(user))*.0001;
 }
#endif
 return 0.;
}
void FTableau::Bench(){
 const double now=FPlatformTime::Seconds();
 static double started=0.,since=0.;
 static int stage=0;
 static double cpuSince=0.;
 static TArray<FFluidSample> window;
 if(Frame<8){Home();return;}
 if(!started){started=since=now;cpuSince=ProcessCPUTime();return;}
 const double elapsed=now-started;
 if(!Samples.IsEmpty())window.Add(Samples.Last());
 auto output=[&](const TCHAR* name){
  if(window.Num()<2)return;
  TArray<double> t;
  double sum=0.,cpu=0.,graphics=0.,gpu=0.,physics=0.,dig=0.,part=0.;
  for(auto& item:window){t.Add(item.RealSeconds);sum+=item.RealSeconds;cpu+=item.Game;graphics+=item.Render;gpu+=item.Gpu;physics+=item.Physics;dig+=item.Carve;part+=item.Script;}
  t.Sort();
  int n=t.Num();
  FString result=FString::Printf(TEXT("LIVE %s seconds=%.2f frames=%d fps=%.2f gt=%.2f rt=%.2f gpu=%.2f p50=%.2f p95=%.2f p99=%.2f sim=%.2f carve=%.2f tickMs=%.2f active=%d parked=%d fixtures=%d chunks=%d hit=%d MB=%.1f width=%d height=%d scale=%.0f limit=%d pass=%d joined=%d awake=%d"),
   name,now-since,n,n*1000./sum,cpu/n,graphics/n,gpu/n,t[n/2],t[int(n*.95)],t[int(n*.99)],physics/n,dig/n,part/n,Debris.Num(),Stock.Num(),Fixtures.Num(),VisualCount(),Hits,UsedRam,Width,Height,ActiveScale,LiveCap,Lap,Clustered,BusyCount);
  int64 panels=0,parked=0;
  auto bytes=[](const FSurface& g)->int64{
   return int64(g.Pt.GetAllocatedSize())+g.Ind.GetAllocatedSize()+g.Norm.GetAllocatedSize()+g.Col.GetAllocatedSize();
  };
  for(auto& panel:Tiles)panels+=bytes(panel.Data)+(panel.Saved?bytes(*panel.Saved):0);
  for(auto& it:Stock)parked+=bytes(it.Value.Surface)+it.Value.Shape.GetAllocatedSize();
  result+=FString::Printf(TEXT(" tileMB=%.1f archiveMB=%.1f floor=%d stack=%d recut=%d"),double(panels)/1048576.,double(parked)/1048576.,FloorHits,StackHits,Refractures);
  result+=FString::Printf(TEXT(" gpuGrains=%d cpuGrains=%d spawned=%d"),GrainCount,Chips.Num(),GpuEmitted);
  result+=FString::Printf(TEXT(" gpuMist=%d"),int(GpuMist));
  double currentCPU=ProcessCPUTime(),totalCPU=FMath::Max(0.,currentCPU-cpuSince);
  cpuSince=currentCPU;
  result+=FString::Printf(TEXT(" cpuMs=%.2f cpuCores=%.3f"),totalCPU/n,totalCPU/1000./(now-since));
  UE_LOG(LogTemp,Display,TEXT("%s"),*result);
  // Shipping suppresses normal engine logging. An explicit -Audit -TimedRun
  // request writes only the metrics of this pass to the output directory.
  static FString report;
  report+=result+TEXT("\n");
  FFileHelper::SaveStringToFile(report,*(Folder/TEXT("benchmark.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
  int asleep=0,visible=0,fast=0,small=0;
  for(auto& a:Debris){
   auto& v=a.Value;asleep+=int(v.Resting||!v.Body->RigidBodyIsAwake());
   fast+=int(v.Sample.SizeSquared()>210.*210.);
   small+=int(v.Role==5);visible+=v.Geometry.Ind.Num()/3;
  }
  auto cost=[&](int k){return HotCosts[k]/n;};
  UE_LOG(LogTemp,Display,TEXT("STEPS %s grid=%.3f renew=%.3f collisions=%.3f letgo=%.3f draw=%.3f pieces=%.3f rest=%.3f pack=%.3f calls=%.2f asleep=%d fast=%d small=%d tris=%d"),
   name,cost(0),cost(1),cost(2),cost(3),cost(4),cost(5),cost(6),cost(7),double(ContactCount)/n,asleep,fast,small,visible);
  ContactCount=0;for(double& c:HotCosts)c=0.;
  since=now;window.Reset();
 };
 double duration=FMath::Clamp(Option(TEXT("Soak="),30),8,360);
 if(stage==0&&elapsed>4.5){output(TEXT("startup"));stage=1;}
 if(stage==1&&elapsed>10.5){
  output(TEXT("idle"));stage=2;
  Size=FMath::Clamp(Option(TEXT("Intensity="),1),0,2);
  Key(EKeys::B,IE_Pressed);
 }
 if(stage==2&&elapsed>10.5+duration*.5){output(TEXT("early"));stage=3;}
 if(stage==3&&elapsed>10.5+duration){
  output(TEXT("late"));stage=4;
  if(Infinite)EndStorm();
 }
 if(stage==4&&elapsed>10.5+duration+5.){output(TEXT("coast"));stage=5;}
 if(stage==5&&elapsed>10.5+duration+11.){
  output(TEXT("settled"));stage=6;Report(TEXT("live_end"));
  UE_LOG(LogTemp,Display,TEXT("LIVE_END"));FPlatformMisc::RequestExit(false);
 }
}
