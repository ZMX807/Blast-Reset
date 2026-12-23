// Contact plumes keep a fixed local vertex buffer. Only an epoch, weight
// and emitter position are updated per new contact. Motion, view alignment,
// soft edges and alpha are evaluated in the material including when paused.
bool FTableau::PrepareMist(){
 if(Series||FParse::Param(FCommandLine::Get(),TEXT("CpuMist")))return false;
 auto* base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Look/M_ContactMist.M_ContactMist"));
 if(!base)return false;
 FRandomStream r(17641);
 for(int index=0;index<26;index++){
  auto* ink=UMaterialInstanceDynamic::Create(base,Stage);
  auto* card=NewMesh(ink);
  TArray<V> p;TArray<int32> t;TArray<FVector2D> uv,a,b,c;
  for(int j=0;j<4;j++){
   int z=4*j;V dir=r.VRand();dir.Z=.37+r.FRand()*.77;
   double w=112.+163.*r.FRand(),life=.68+.85*r.FRand(),spin=r.FRand()*2.*PI;
   for(int k=0;k<4;k++){
    double x=(k==1||k==2)?1.:0.,y=k>=2?1.:0.;
    p.Add(V(0.,x-.5,.5-y));uv.Emplace(x,y);
    a.Emplace(dir.X,dir.Y);b.Emplace(dir.Z,w);c.Emplace(life,spin);
   }
   t.Append({z,z+1,z+2,z+2,z+3,z});
  }
  card->SetCastShadow(false);card->SetVisibility(false);card->SetBoundsScale(1190.f);
  card->SetVisibleInRayTracing(false);card->bUseAsOccluder=false;
  card->CreateMeshSection_LinearColor(0,p,t,{},uv,a,b,c,TArray<FLinearColor>{},{},false,false);
  DustCloud.Add(FStoneDust{card,ink});
 }
 GpuMist=true;UE_LOG(LogTemp,Display,TEXT("CONTACT_MIST gpu=1 sheets=%d"),DustCloud.Num());
 return true;
}
void FTableau::BurstMist(V pos,double force){
 auto& group=DustCloud[(CloudCursor++)%DustCloud.Num()];
 pos.Z=FMath::Max(32.,pos.Z);
 group.Start=Time;group.Duration=1.56;
 group.Card->SetWorldLocation(pos);
 group.Ink->SetScalarParameterValue(TEXT("Weight"),float(force));
 group.Ink->SetScalarParameterValue(TEXT("Epoch"),World->GetTimeSeconds());
 group.Card->SetVisibility(true);
}
