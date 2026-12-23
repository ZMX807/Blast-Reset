// Fracture noise is shared by both sides of each slice. Sampling positions,
// rather than triangle indices, keeps adjacent exterior and cap edges together.
static void BrokenEdge(FSurface& g,V origin,V axis,int salt){
 if(g.Ind.Num()<=0||g.Ind.Num()>52000)return;
 V tangent,bitangent;axis.FindBestAxisVectors(tangent,bitangent);
 double off=(salt%1321)*.127;
 auto displace=[&](FCutV v){
  V rel=v.P-origin;double x=rel.Dot(tangent),y=rel.Dot(bitangent);
  double height=FMath::PerlinNoise2D(FVector2D(x*.026+off,y*.026-off))*24.+
                FMath::PerlinNoise2D(FVector2D(x*.085,y*.085+off))*8.;
  v.P+=height*axis;
  float dark=float(.81+.19*FMath::PerlinNoise2D(FVector2D(y*.063+off,x*.052)));
  v.C=v.C*dark;v.C.A=1.f;
  return v;
 };
 FSurface rough;rough.Pt.Reserve(g.Pt.Num()+160);rough.Ind.Reserve(g.Ind.Num()+200);
 for(int j=0;j+2<g.Ind.Num();j+=3){
  FCutV src[]={g.Vertex(g.Ind[j]),g.Vertex(g.Ind[j+1]),g.Vertex(g.Ind[j+2])};
  bool flat[3];int same=0;
  for(int n=0;n<3;n++){
   flat[n]=FMath::Abs((src[n].P-origin).Dot(axis))<.033;
   same+=flat[n]?1:0;
  }
  if(!same){rough.Tri(src[0],src[1],src[2]);continue;}
  TArray<FCutV,TInlineAllocator<85>> ring;
  for(int n=0;n<3;n++){
   int next=(n+1)%3;FCutV a=src[n],b=src[next];
   ring.Add(flat[n]?displace(a):a);
   if(!flat[n]||!flat[next])continue;
   int steps=FMath::Clamp(FMath::CeilToInt(V::Dist(a.P,b.P)/26.),1,24);
   for(int i=1;i<steps;i++){
    float t=float(i)/steps;
    ring.Add(displace({FMath::Lerp(a.P,b.P,double(t)),FMath::Lerp(a.N,b.N,double(t)).GetSafeNormal(),FMath::Lerp(a.C,b.C,t)}));
   }
  }
  if(ring.Num()==3){rough.Tri(ring[0],ring[1],ring[2]);continue;}
  FCutV center={(src[0].P+src[1].P+src[2].P)/3.,(src[0].N+src[1].N+src[2].N).GetSafeNormal(),(src[0].C+src[1].C+src[2].C)*(1.f/3.f)};
  if(same==3)center=displace(center);
  for(int i=0;i<ring.Num();i++){
   auto a=ring[i],b=ring[(i+1)%ring.Num()],c=center;
   if(same==3){
    V n=(c.P-a.P).Cross(b.P-a.P).GetSafeNormal();
    if(n.Dot(c.N)<0)n=-n;
    a.N=b.N=c.N=n;
    float contrast=float(.93+.17*sin(a.P.X*.26+a.P.Y*.123+a.P.Z*.43));
    c.C*=contrast;
   }
   rough.Tri(a,b,c);
  }
 }
 g=MoveTemp(rough);
}
