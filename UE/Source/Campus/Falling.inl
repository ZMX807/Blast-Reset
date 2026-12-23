// State shared by the support graph, Chaos bodies and the interactive camera.
 #include "PerformanceState.inl"
 TArray<AActor*> Racks;
 int Rack=0;
 FBuildingRun Houses[45];
 TArray<FScreenBatch> Batches;
 TArray<FRelease> Pending;
 TMap<int,FChunk> Debris;
 TMap<UPrimitiveComponent*,int> Bodies,Fixtures;
 TArray<FContactEvent> Contacts;
 TArray<FWaveMark> Wave;
 TArray<FStoneDust> DustCloud;
 UBoxComponent* Ground=nullptr;
 UPhysicalMaterial* Gravel=nullptr;
 UMaterialInterface *Rubble=nullptr,*Envelope=nullptr,*Bough=nullptr;
 double LastSim=0.;
 int RestEvents=0,RestCount=0,Woken=0,Recovered=0;
 void Wake(FChunk& piece);
 void WakeAbove(V location,double radius);
 ADiorama* Owner=nullptr;
 TArray<uint8> Rumble,Clink[6];
 int Mode=0,NextChunk=1,CutTotal=0,FloorHits=0,StackHits=0,Secondary=0,ImpactSounds=0,Impacts=0,WaveCount=0,CloudCursor=0;
 int Refractures=0,DirectSplits=0,DynamicMade=0,ConvexMade=0;
 double NextAudio=0.,NextDust=0.,NextThud=0.;
 bool Wide=false,Series=false,Snap=false,Verify=false;
 FVector2D ModeRect{0,0};
 int ShotID=0,MaxFrames=0,Offset=0;
 UMaterialInstanceDynamic* Drawing=nullptr;
 void Workbench();
 // These arrays are populated exclusively by the three production cameras.
 struct FLift {
  Mesh* Item=nullptr;
  V Anchor=V::ZeroVector,Gap=V::ZeroVector;
  double Start=0.,Span=1.,Scale=0.;
  int Axis=0;
  bool Done=false;
 };
 TArray<FLift> Lifts;
 void AssemblyTrack(double f);
 void GalleryTrack(int n);
 UDirectionalLightComponent* FilmSun=nullptr;
 USceneCaptureComponent2D* BCamera=nullptr;
 void OtherAngle(int n);
 void CompositeAngles(int n,TArray<FColor>& pixels,FIntPoint size);
 int TwinTakes=0;
 bool BRecording=false;
 TArray<Mesh*> BDust;
 void SyncDust();

 void Flush();
 void Attach(int group);
 void Connect(int a,int b,FBuildingRun& home);
 void Fixture(int index);
 void Unpin(FTile& tile);
 void Supports(int group,const FTarget& hit,bool setup=false);
 void CutSeams(int group,const TArray<FCutHalf>& planes,const FBox& box);
 void Unseat(int id,const FTarget& hit,bool direct);
 void Release(const FRelease& job);
 int SpawnPiece(FSurface&& surface,const FTransform& space,int tag,int role,int gen,V velocity,V spin,const FBox* full=nullptr,int reuse=0,const TArray<V>* known=nullptr);
 void ErasePiece(int id);
 bool SplitPiece(int id,V hit,V push,double gain,bool mechanical=false);
 void Ripple(const FTarget& hit);
 void Sim();
 void OnContact(UPrimitiveComponent* self,UPrimitiveComponent* other,V impulse,V point,V normal);
 void Sound(const TArray<uint8>& audio,double gain,double pitch);
 void ContactDust(V pos,double force);
 void StartWave(const FTarget& spot);
 void ClickAt(const FTarget& spot);
 void SelectMode(int number);
 void CycleMode(int direction);
 void GrandEffect(FTarget spot);
 #include "BasinState.inl"
 #include "WalkState.inl"
 void WaveStep();
 void Director();
 void BuildFilm(double t);
 void Audit();
 void Report(const TCHAR* label);
