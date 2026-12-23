#pragma once
// Age only the exposed pieces. Base façade colours, including glazing and trim,
// survive on the outside while each newly cut surface has its own edge detail.
static void DustColour(FSurface& g,const FTarget& impact,double amount,int seed){
 FRandomStream rng(seed);
 const double layer=rng.FRandRange(.725f,1.045f);
 for(int k=0;k<g.Pt.Num();k++){
  const V p=g.Pt[k];
  float proximity=float(sat(1.33-V::Dist(p,impact.Pos)/(impact.Radius*1.36)));
  float shade=float(layer*(.99-.376*amount*proximity)*(.91+.09*sin(p.X*.0218+p.Z*.0123+p.Y*.0171)));
  auto& c=g.Col[k];
  float lum=c.GetLuminance();
  float mix=float(.335+amount*.191);
  c=FMath::Lerp(c,C(lum*.952f,lum*1.01f,lum*1.136f),mix)*shade+C(.044f,.043f,.041f)*(.54f+proximity*.78f);
  c.A=1.f;
 }
}
static void ShellTinyPlate(FSurface& g){
 if(!g.Pt.Num()||g.Ind.Num()>6000)return;
 V ext=FBox(g.Pt).GetExtent();
 if(ext.GetMin()>4.8||ext.GetMax()<28.)return;
 int thin=ext.X<ext.Y?0:1;if(ext.Z<ext[thin])thin=2;
 V down=V::ZeroVector;down[thin]=-FMath::Clamp(15.-ext[thin]*2.,6.,14.);
 int end=g.Ind.Num();
 auto under=[&](FCutV pt){
  pt.P+=down;pt.N=-pt.N;pt.C=C(.158f,.132f,.11f);return pt;
 };
 for(int i=0;i<end;i+=3){
  FCutV v[]={g.Vertex(g.Ind[i]),g.Vertex(g.Ind[i+1]),g.Vertex(g.Ind[i+2])};
  if(FMath::Abs(v[0].N[thin])<.59)continue;
  g.Tri(under(v[0]),under(v[2]),under(v[1]));
  for(int j=0;j<3;j++){
   V a=v[j].P,b=v[(j+1)%3].P,n=(b-a).Cross(down).GetSafeNormal();
   if(n.IsNearlyZero())continue;
   C col(.227f,.184f,.157f);
   g.Tri({a,n,col},{b,n,col},{b+down,n,col*.73f});
   g.Tri({a,n,col},{b+down,n,col*.73f},{a+down,n,col*.76f});
  }
 }
}
static void GritOnCut(FSurface& geo,V origin,V axis,int seed){
 FRandomStream stream(seed);
 int limit=geo.Ind.Num(),dust=0;
 for(int k=0;k<limit&&dust<13;k+=3){
  for(int j=0;j<3&&dust<13;j++){
   V a=geo.Pt[geo.Ind[k+j]],b=geo.Pt[geo.Ind[k+(j+1)%3]];
   if(FMath::Abs((a-origin).Dot(axis))>.125||FMath::Abs((b-origin).Dot(axis))>.125)continue;
   V d=b-a;double len=d.Size();
   if(len<33.||len>950.)continue;
   V across=axis.Cross(d).GetSafeNormal();
   if(across.IsNearlyZero())continue;
   int count=FMath::Clamp(int(len/27.),1,7);
   for(int q=0;q<count&&dust<13;q++){
    V p=a+d*((q+.15+stream.FRand()*.64)/count);
    double amp=stream.FRandRange(4.5f,11.2f);
    V u=d.GetSafeNormal()*amp*1.58,v=across*amp;
    V top=p+axis*amp*.97+across*amp*.21;
    C col=C(.343f,.302f,.243f)*stream.FRandRange(.48f,1.14f);col.A=1.f;
    auto tri=[&](V x,V y,V z){
     V n=(z-x).Cross(y-x).GetSafeNormal();
     geo.Tri({x,n,col*.84f},{y,n,col},{z,n,col*.75f});
    };
    tri(p-u,p+v,top);tri(p+v,p+u,top);
    tri(p+u,p-v,top);tri(p-v,p-u,top);
    dust++;
   }
  }
 }
}
