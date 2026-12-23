// The little decorative chips are one opaque draw per emission. The material
// reads per-chip attributes and the paused game clock. There is no per-frame
// CPU position update, dynamic rigid body, collision callback or GPU readback.
void FTableau::PrepareCinders(){
 if(Series||FParse::Param(FCommandLine::Get(),TEXT("CpuSpecks")))return;
 auto* style=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Look/M_CinderFlow.M_CinderFlow"));
 if(!style)return;
 for(auto& sheet:Cinders){
  sheet.Material=UMaterialInstanceDynamic::Create(style,Stage);
  sheet.Draw=NewMesh(sheet.Material);
  sheet.Draw->SetCastShadow(false);
  sheet.Draw->SetVisibility(false);sheet.Draw->SetVisibleInRayTracing(false);
  sheet.Draw->bUseAsOccluder=false;
 }
 ShaderGrains=true;
 UE_LOG(LogTemp,Display,TEXT("CINDER_FLOW ready layers=%d"),int(UE_ARRAY_COUNT(Cinders)));
}
void FTableau::RetireCinders(bool reset){
 if(!ShaderGrains||(!reset&&!GrainCount))return;
 for(auto& sheet:Cinders){
  if(!sheet.Size||(!reset&&Time<sheet.Until))continue;
  sheet.Draw->SetVisibility(false);GrainCount-=sheet.Size;sheet.Size=0;
 }
 if(reset)NextCinder=GrainCount=0;
}
void FTableau::EmitCinders(const FTarget& hit,const TArray<FCutFace>& faces,const TArray<double>& areas,int count){
 if(count<=0||!ShaderGrains||faces.IsEmpty()||areas.IsEmpty())return;
 auto& burst=Cinders[(NextCinder++)%UE_ARRAY_COUNT(Cinders)];
 const int budget=MaxSparks*(Extra>=3?2:1);
 GrainCount-=burst.Size;burst.Size=0;
 int qty=FMath::Min(Extra>=3?count*2:count,budget);
 for(int32 k=1;GrainCount+qty>budget&&k<=int32(UE_ARRAY_COUNT(Cinders));k++){
  auto& oldest=Cinders[(NextCinder+k-1)%UE_ARRAY_COUNT(Cinders)];
  if(!oldest.Size)continue;
  GrainCount-=oldest.Size;oldest.Size=0;oldest.Draw->SetVisibility(false);
 }
 FRandomStream r(419*Hits+3529*int(NextCinder)+379);
 TArray<V> pos,norm;
 TArray<FVector2D> uv0,uv1,uv2,uv3;
 TArray<C> color;TArray<int32> indices;
 const int nv=qty*7;
 pos.Reserve(nv);norm.Reserve(nv);color.Reserve(nv);indices.Reserve(qty*30);
 uv0.Reserve(nv);uv1.Reserve(nv);uv2.Reserve(nv);uv3.Reserve(nv);
 V center=hit.Pos;
 double limit=2260.;
 for(int j=0;j<qty;j++){
  int at=FMath::Clamp(Algo::LowerBound(areas,areas.Last()*r.FRand()),0,faces.Num()-1);
  const auto& f=faces[at];const V n=hit.Normal;
  const double u=r.FRand(),v=(1.-u)*r.FRand();
  const double sz=FMath::Min(435.,hit.Radius)*(.012+.074*FMath::Square(r.FRand()))*(j>=count?.43:1.);
  V origin=f.A.P*u+f.B.P*v+f.C.P*(1.-u-v)+n*(5.+sz*.51);
  double ground=FloorAt(origin)+.9+sz*.60;origin.Z=FMath::Max(origin.Z,ground+.2);
  V radial=(origin-center).GetSafeNormal();
  V motion=(n*(318.+r.FRand()*731.)+radial*(160.+r.FRand()*510.)+r.VRand()*246.+V(0,0,144.))*(j%4==0?.34:1.);
  double key=r.FRandRange(.01f,.999f)*(j%2==0?-1.:1.);
  const V axis=V(sz,sz*(.52+.61*r.FRand()),sz*(.27+.41*r.FRand()));
  const FQuat turn=FQuat(n,r.FRand()*2.*PI)*FQuat::FindBetweenNormals(V::UpVector,n);
  const auto paint=FMath::Lerp(f.A.C,C(.34f,.295f,.25f),r.FRandRange(.23f,.58f));
  int k=pos.Num();
  auto push=[&](V p,float light){
   V delta=turn.RotateVector(axis*p);
   pos.Add(origin-center+delta);norm.Add(turn.RotateVector(p.GetSafeNormal()));
   C col=paint*light;col.A=1.;color.Add(col);
   uv0.Emplace(delta.X,delta.Y);uv1.Emplace(delta.Z,motion.X);
   uv2.Emplace(motion.Y,motion.Z);uv3.Emplace(origin.Z-ground,key);
  };
  push(V(.092,-.21,1.),1.11f);push(V(-.24,.178,-.79),.69f);
  for(int m=0;m<5;m++){
   double phase=(m+r.FRand()*.19)*2.*PI/5.;
   push(V(cos(phase)*(.73+.41*r.FRand()),sin(phase),r.FRand()*.38-.19),r.FRandRange(.74f,1.13f));
   int a=k+2+m,b=k+2+(m+1)%5;
   indices.Append({k,b,a,k+1,a,b});
  }
  const double fall=origin.Z-ground;
  const double land=(motion.Z+sqrt(motion.Z*motion.Z+1960.*fall))/980.;
  limit=FMath::Max(limit,fall+motion.Size2D()*(FMath::Min(land,2.5)+.58)+210.);
 }
 FBox range(pos);
 burst.Material->SetScalarParameterValue(TEXT("Epoch"),World->GetTimeSeconds());
 burst.Draw->SetWorldLocation(center);
 burst.Draw->SetBoundsScale(float(1.+limit/FMath::Max(1.,range.GetExtent().Size())));
 burst.Draw->CreateMeshSection_LinearColor(0,pos,indices,norm,uv0,uv1,uv2,uv3,color,{},false,false);
 burst.Draw->SetVisibility(true);
 burst.Size=qty;burst.Until=Time+5.71;GrainCount+=qty;GpuEmitted+=qty;
}
