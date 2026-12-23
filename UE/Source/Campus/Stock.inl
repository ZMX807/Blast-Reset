#pragma once
// Frozen pieces retain their own geometry and pick IDs. A small batch shares
// one UE primitive and one compound collision body in between impacts.
struct FRestStone {
 int Family=0,Generation=0,Role=0,Batch=0;
 FBox WorldBox{ForceInit};
 FSurface Surface;
 TArray<V> Shape;
};
struct FRestGroup{
 FBox WorldBox{ForceInit};
 TArray<int32> Keys;
 Mesh* Combined=nullptr;
 bool Dirty=false;
};
struct FDeferredChip{
 int Id;
 double Force;
 FTarget Hit;
};
struct FFluidSample{
 double RealSeconds=0.,Game=0.,Render=0.,Gpu=0.,Script=0.,Carve=0.,Physics=0.;
};
struct FStormPuff{
 Mesh* Card=nullptr;
 UMaterialInstanceDynamic* Ink=nullptr;
 V Bias=V::ZeroVector;
 float Angle=0.,Seed=0.;
 int Kind=0;bool Rolling=false;
};
struct FStormSky{
 FSheetSet Sheets;
 bool Live=false;
 V Pos=V::ZeroVector;
 double Start=-100.,Range=1.;
 TArray<FStormPuff> Puffs;
 UPointLightComponent* Light=nullptr;

};
struct FPreferences{
 int Quality=3,Output=4,Window=0,Scale=5,Limit=2,Shadow=2,AA=2,Effects=2,Physics=2,Adapt=1,Sync=0,Reduced=0,Monitor=0;
 int Invert=0,Shake=2,Volume=8,AO=1,Sharp=3,Energy=1,GuideMode=1,MouseSpeed=5;
};
struct FMenuRect{
 int Key=0,Action=0;
 FVector2D Low,High;
 bool Hit(FVector2D p)const{return p.X>=Low.X&&p.Y>=Low.Y&&p.X<High.X&&p.Y<High.Y;}
};
