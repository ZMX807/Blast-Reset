 // Surface data live on a sparse grid in model coordinates. Adjacent patches
 // use the same samples on both sides of a seam, also after repeated edits.
 struct FLoam {
  float Z=14.f,Blend=0.f,Shade=0.f,Shale=0.f;
 };
 struct FLandPatch {
  FSurface Display;
  Mesh* Solid=nullptr;
  Mesh* View=nullptr;
  FBox Box{ForceInit};
 };
 struct FLandFragment {V Origin,Direction;double Width;int Tag,Seed;};
 TMap<FIntPoint,FLoam> Topography;
 TMap<FIntPoint,FLandPatch> BasinTiles;
 TMap<int,TArray<UBoxComponent*>> FlatRows;
 TSet<UPrimitiveComponent*> BasinContacts;
 TArray<FLandFragment> GravelQueue;
 double FloorAt(const V& p)const;
 void CutBasin(const FTarget& hit);
 void ResetLand();
 void RefreshLand(FIntPoint key);
 void RefillRow(int x);
 void ScatterRim();
 int BasinHits=0,BasinSplashes=0,BasinBodies=0;
 double BasinElapsed=0.;
 bool IsGround(UPrimitiveComponent* c)const{return c==Ground||(!BasinContacts.IsEmpty()&&BasinContacts.Contains(c));}
