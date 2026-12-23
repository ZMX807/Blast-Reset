#include "Diorama.h"
#include "Widgets/SWindow.h"
#include "DynamicRHI.h"
#include "Async/ParallelFor.h"
#include "RenderTimer.h"
#include "PSOPrecache.h"
#include "LocalVertexFactory.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#undef near
#undef far
#endif
#include "CompGeom/ConvexHull3.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/ConfigCacheIni.h"
#include "GenericPlatform/GenericApplication.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Algo/BinarySearch.h"
#include "Kismet/KismetSystemLibrary.h"
#include "LocalDust.inl"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/BoxComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Camera/CameraActor.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/App.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif
using V=FVector;
using C=FLinearColor;
using Mesh=UProceduralMeshComponent;
static V W(double x,double y,double z){return V(225-z,x-325,y)*100.;}
static FString Media(const TCHAR* filename){return FPaths::ProjectContentDir()/TEXT("CampusData")/filename;}
static int32 Option(const TCHAR* name,int32 def){FParse::Value(FCommandLine::Get(),name,def);return def;}
static double sat(double x){return FMath::Clamp(x,0.,1.);}
static double smooth(double x){x=sat(x);return x*x*(3-2*x);}

#include "Engine/Texture2D.h"
#include "Engine/LocalPlayer.h"
#include "Components/SkyLightComponent.h"
#include "Engine/SkyLight.h"
#include "InputCoreTypes.h"
struct FCutV {V P,N;FLinearColor C;};
struct FCutFace {FCutV A,B,C;};
struct FCutHalf {V Axis;double Limit;};
#include "sl_subtract4.inl"
#include "sl_ray5.inl"
#include "sl_shard5.inl"

struct FSurface {
 TArray<V> Pt,Norm;
 TArray<int32> Ind;
 TArray<C> Col;
 FCutV Vertex(int k)const{return {Pt[k],Norm[k],Col[k]};}
 int Add(const FCutV& v){Norm.Add(v.N);Col.Add(v.C);return Pt.Add(v.P);}
 void Tri(FCutV a,FCutV b,FCutV c){Ind.Add(Add(a));Ind.Add(Add(b));Ind.Add(Add(c));}
};
#include "PackedView.inl"
#include "Panels.inl"
#include "BatchTypes.inl"
#include "Stock.inl"
struct FChip {UBoxComponent* Body;Mesh* Model; double Spawn;};
struct FPuff {Mesh* Card; UMaterialInstanceDynamic* Ink; V A;double Rand,Spin;int Kind;bool Rolling=false;};
struct FRupture {
 FSheetSet Sheets;
 TUniquePtr<FSheetSet> SideSheets;
 FTarget Spot;double Start=-100.;bool Cut=false,Auto=false;V Launch,Anchor=V::ZeroVector,AxisLocal=V::UpVector;
 TArray<FPuff> Puffs;UPointLightComponent* Flash=nullptr;Mesh* Slug=nullptr;
 TWeakObjectPtr<UAudioComponent> Player;
 void StopSound(){
  if(UAudioComponent* component=Player.Get()){
   component->Stop();
   component->DestroyComponent();
  }
  Player.Reset();
 }
};
struct FTableau {
 #include "Falling.inl"
 UWorld* World=nullptr;
 APlayerController* PC=nullptr;
 ACameraActor* Cam=nullptr;
 AActor* Stage=nullptr;
 UMaterialInterface *Stone=nullptr,*Hot=nullptr;
 TArray<uint8> Audio;
 TArray<FTile> Tiles;
 TArray<FChip> Chips;
 FRupture Bursts[7];
 TArray<UTexture2D*> Overlay;
 FRandomStream Seed{4907};
 V Eye,Look=V::ZeroVector,Goal=V::ZeroVector;
 double Fov=59.,Time=0.,Yaw=0,Pitch=30.,Distance=150,Range=150,Shake=-80,LastTap=-20;
 FVector2D Down{0,0},Prev{0,0},Mouse{0,0};
 bool Hidden=false,Left=false,Right=false,Dragged=false,Ready=false;
 int Hits=0,Touches=0,Size=1,Shot=0,Frame=-1;
 bool Reel=false;bool Demo=false;bool DualFilm=false;FString Folder;
 int Width=0,Height=0;
 void Init(UWorld* w);
 bool PackedDisplay=false;
 Mesh* NewMesh(UMaterialInterface* mat,USceneComponent* parent=nullptr,bool pack=false);
 UBoxComponent* BoxAt(V pos,V ext,bool floor=false);
 void Read();
 void Sky();
 void Effects(FRupture& e);
 void Fx(FRupture& e,double t);
 bool Pick(FVector2D mouse,FTarget& pick);
 bool Ray(V p,V dir,FTarget& pick);
 void Carve(const FTarget& hit);
 void Fire(FTarget spot);
 void Breakup(const FTarget& hit,const TArray<FCutFace>& removed);
 void Reset();
 void Home();
 void Camera(double dt);
 void Run(float dt);
 void Key(FKey key,EInputEvent evt);
 void Write(FViewport* view);
};
Mesh* FTableau::NewMesh(UMaterialInterface* mat,USceneComponent* parent,bool pack){
 auto* owner=parent?parent->GetOwner():Racks.IsEmpty()?Stage:Racks[Rack++%Racks.Num()];
 Mesh* m=(pack&&PackedDisplay)?static_cast<Mesh*>(NewObject<UCampusView>(owner)):NewObject<Mesh>(owner); m->SetMobility(EComponentMobility::Movable);
 m->SetupAttachment(parent?parent:owner->GetRootComponent());m->SetCollisionEnabled(ECollisionEnabled::NoCollision);m->SetGenerateOverlapEvents(false);m->SetCanEverAffectNavigation(false);m->SetMaterial(0,mat);m->RegisterComponent();return m;
}
UBoxComponent* FTableau::BoxAt(V pos,V ext,bool floor){
 auto b=NewObject<UBoxComponent>(Racks.IsEmpty()?Stage:Racks[Rack++%Racks.Num()]);
 b->SetMobility(floor?EComponentMobility::Static:EComponentMobility::Movable);b->InitBoxExtent(ext);
 b->SetWorldLocation(pos);b->SetCanEverAffectNavigation(false);b->SetGenerateOverlapEvents(false);
 b->SetCollisionObjectType(floor?ECC_WorldStatic:ECC_PhysicsBody);b->SetCollisionResponseToAllChannels(ECR_Block);
 b->SetCollisionEnabled(floor?ECollisionEnabled::PhysicsOnly:ECollisionEnabled::NoCollision);
 b->SetHiddenInGame(true);b->RegisterComponent();return b;
}
#include "Canopy.inl"
void FTableau::Read(){
 TArray<uint8> Bytes; if(!FFileHelper::LoadFileToArray(Bytes,*Media(TEXT("model.bin")))){UE_LOG(LogTemp,Error,TEXT("Missing model.bin"));return;}
 const uint8* ptr=Bytes.GetData();
 auto I=[&](){int32 x; FMemory::Memcpy(&x,ptr,4);ptr+=4;return x;};
 auto Point=[&](){FVector3f a;FMemory::Memcpy(&a,ptr,12);ptr+=12;return V(a);};
 int32 count=I();
 for(int32 j=0;j<count;j++){
  int role=I(),batch=I();V core=Point(),size=Point();int id=I();V pos=Point();Point();int nv=I(),nt=I();
  TArray<V> pts,norm;TArray<int32> tris;TArray<C> cols;pts.Reserve(nv);norm.Reserve(nv);cols.Reserve(nv);
  for(int k=0;k<nv;k++){
   pts.Add(Point()+pos);norm.Add(Point());V col=Point();cols.Emplace(col.X,col.Y,col.Z,1);
  }
  tris.SetNumUninitialized(nt);FMemory::Memcpy(tris.GetData(),ptr,nt*4);ptr+=nt*4;

  FTile& tile=Tiles.AddDefaulted_GetRef();
  tile.Tag=id;tile.Core=FBox(core-size,core+size);tile.Role=role;tile.Batch=batch;
  if(!Batches.IsValidIndex(batch))Batches.SetNum(batch+1);
  auto& bin=Batches[batch];
  if(!bin.Model)bin.Model=NewMesh(Structure(id)?Envelope:(id==15||id==16)?Bough:Stone,nullptr,true);
  bin.Members.Add(j);bin.Tag=id;
  tile.Model=bin.Model;Houses[id].Indices.Add(j);
  tile.Data={MoveTemp(pts),MoveTemp(norm),MoveTemp(tris),MoveTemp(cols)};
  tile.Commit();if(id>=1&&id<=44)Houses[id].Bounds+=tile.Bounds;
 }
 LoadFoliage();Flush();
 UE_LOG(LogTemp,Display,TEXT("SANDBOX_LOADED %d mesh nodes / %d visual batches, %lld bytes"),Tiles.Num(),Batches.Num(),(long long)(ptr-Bytes.GetData()));
}
static void Paint(Mesh* m,TArray<V> verts,TArray<int32> ids,TArray<C> cols,TArray<FVector2D> uv={}){
 m->SetCastShadow(false);m->CreateMeshSection_LinearColor(0,verts,ids,{},uv,cols,{},false,false);
}
#include "Workbench.inl"
#include "Aggregate.inl"
#include "BrokenEdge.inl"
#include "Supports.inl"
#include "Archive.inl"
#include "Basin.inl"
#include "Compact.inl"
#include "ChaosPieces.inl"
#include "ContactMist.inl"
#include "Contacts.inl"
#include "Storm.inl"
static void Flicker(UMaterialInstanceDynamic* ink,double frame,bool roll){
 double f=sat(frame)*(roll?15.:15.99);
 int id=int(f);
 auto uv=[](int j){return C((j%4)*.25f+.00025f,(j/4)*.25f+.00025f,0,0);};
 ink->SetVectorParameterValue(TEXT("Cell"),uv(id));
 if(roll){
  ink->SetVectorParameterValue(TEXT("Next"),uv(FMath::Min(15,id+1)));
  ink->SetScalarParameterValue(TEXT("Phase"),float(f-id));
 }
}
#include "BatchedFX.inl"
#include "Cinders.inl"
#include "Crown.inl"
#include "Frames.inl"
#include "Settings.inl"
#include "FramePacing.inl"
#include "FreeView.inl"
#include "Traversal.inl"
#include "Walker.inl"
#include "Grips.inl"
#include "Launcher.inl"
#include "Interface.inl"
#include "UITest.inl"
void FTableau::Sky(){
 auto dome=NewMesh(Hot);TArray<V> pos;TArray<C> rgb;TArray<int32> idx;
 for(int j=0;j<=40;j++)for(int k=0;k<=72;k++){
  double p=PI*(j/40.-.5),a=2*PI*k/72.;V q(cos(p)*cos(a),cos(p)*sin(a),sin(p));
  float f=(float)pow(sat(q.Z*1.6),.53);C c=FMath::Lerp(C(1.03f,1.17f,1.26f),C(.126f,.42f,.88f),f);
  if(q.Z<0)c=FMath::Lerp(C(.136f,.25,.26f),c,(float)exp(q.Z*12.));
  pos.Add(q*250000.);rgb.Add(c);if(j&&k){int n=pos.Num()-1;idx.Append({n,n-1,n-74,n,n-74,n-73});}
 }
 Paint(dome,MoveTemp(pos),MoveTemp(idx),MoveTemp(rgb));
 auto sun=World->SpawnActor<ADirectionalLight>();auto l=CastChecked<UDirectionalLightComponent>(sun->GetLightComponent());
 l->SetMobility(EComponentMobility::Movable);sun->SetActorRotation(FRotator(-46,36,0));l->SetIntensity(4.36f);l->SetShadowBias(.39f);l->SetShadowSlopeBias(.44f);l->SetLightColor(C(1,.905f,.785f));l->SetDynamicShadowDistanceMovableLight(ShotID==1||ShotID==5?104000:53000);l->SetDynamicShadowCascades(4);l->SetAtmosphereSunLight(false);l->SetLightSourceAngle(1.07f);
 if(ShotID>=14){FilmSun=l;if(ShotID==14||ShotID==16)l->SetDynamicShadowDistanceMovableLight(140000.f);}
 auto fog=World->SpawnActor<AExponentialHeightFog>()->GetComponent();fog->SetMobility(EComponentMobility::Movable);
 fog->SetFogDensity(.00355f);fog->SetFogHeightFalloff(.217f);fog->SetFogInscatteringColor(C(.68f,.8f,.87f));fog->SetStartDistance(6500.f);fog->SetFogCutoffDistance(222000.f);
}

void FTableau::Init(UWorld* w){
 World=w;Owner=CastChecked<ADiorama>(w->GetAuthGameMode());PC=World->GetFirstPlayerController();
 Stage=World->SpawnActor<AActor>();auto root=NewObject<USceneComponent>(Stage);Stage->SetRootComponent(root);root->RegisterComponent();
 for(int j=0;j<64;j++){
  auto* owner=World->SpawnActor<AActor>();auto* base=NewObject<USceneComponent>(owner);
  owner->SetRootComponent(base);base->RegisterComponent();Racks.Add(owner);
 }
 Demo=FParse::Param(FCommandLine::Get(),TEXT("WalkTest"));
#if WITH_EDITOR
 Reel=FParse::Param(FCommandLine::Get(),TEXT("FreeReel"));
 if(Reel){Demo=true;Hidden=true;}
#endif
 ShotID=Option(TEXT("Lens="),0);
 DualFilm=ShotID==13;Series=ShotID>0&&!DualFilm;Snap=FParse::Param(FCommandLine::Get(),TEXT("Contact"));
 Verify=FParse::Param(FCommandLine::Get(),TEXT("Audit"));
 MovementTest=Verify&&FParse::Param(FCommandLine::Get(),TEXT("MoveCheck"));
 WalkTest=MovementTest||(Verify&&FParse::Param(FCommandLine::Get(),TEXT("WalkCheck")));
 Timed=Verify&&FParse::Param(FCommandLine::Get(),TEXT("TimedRun"));
 if(Series||Verify||DualFilm){Demo=true;Hidden=Series&&ShotID!=12;}
 MaxFrames=Option(TEXT("Length="),360);Offset=Option(TEXT("Offset="),0);
 if(Demo&&!Timed){FApp::SetUseFixedTimeStep(true);FApp::SetFixedDeltaTime(1./60.);}
 Folder=FPaths::ProjectSavedDir()/TEXT("Checks");FParse::Value(FCommandLine::Get(),TEXT("FramesDir="),Folder);
 IFileManager::Get().MakeDirectory(*Folder,true);
 Cam=World->SpawnActor<ACameraActor>();auto lens=Cam->GetCameraComponent();lens->bConstrainAspectRatio=false;
 auto& pp=lens->PostProcessSettings;
 pp.bOverride_AutoExposureBias=true;pp.AutoExposureBias=-.22f;pp.bOverride_BloomIntensity=true;pp.BloomIntensity=.28f;
 pp.bOverride_VignetteIntensity=true;pp.VignetteIntensity=.221f;pp.bOverride_MotionBlurAmount=true;pp.MotionBlurAmount=0;
 pp.bOverride_AmbientOcclusionIntensity=true;pp.AmbientOcclusionIntensity=1.17f;
 PC->bAutoManageActiveCameraTarget=false;PC->SetViewTarget(Cam);
 FInputModeGameAndUI mode; mode.SetHideCursorDuringCapture(false);mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
 PC->SetShowMouseCursor(true);PC->CurrentMouseCursor=EMouseCursor::Default;PC->DefaultMouseCursor=EMouseCursor::Default;PC->SetInputMode(mode);
 if(auto vc=World->GetGameViewport()){vc->SetMouseCaptureMode(EMouseCaptureMode::CaptureDuringMouseDown);vc->SetMouseLockMode(EMouseLockMode::DoNotLock);}
 if(GEngine)GEngine->bEnableOnScreenDebugMessages=false;
 Stone=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Look/M_Surface.M_Surface"));Hot=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Look/M_Radiant.M_Radiant"));
 Gravel=NewObject<UPhysicalMaterial>(Stage);
 Gravel->Friction=.87f;Gravel->StaticFriction=.94f;Gravel->Restitution=.017f;
 Gravel->SleepLinearVelocityThreshold=11.5f;Gravel->SleepAngularVelocityThreshold=.21f;
 Gravel->SleepCounterThreshold=25;
 Rubble=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Look/M_Rubble.M_Rubble"));
 Envelope=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Look/M_Envelope.M_Envelope"));
 Bough=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Look/M_Bough.M_Bough"));
 if(!Rubble)Rubble=Stone;if(!Envelope)Envelope=Stone;if(!Bough)Bough=Stone;
 // The first fragment can be produced minutes after loading. Precached
 // PSOs do not constitute a live reference to an unused material.
 Owner->SceneResources.Reserve(32);
 Owner->SceneResources.Add(Stone);
 Owner->SceneResources.Add(Hot);
 Owner->SceneResources.Add(Rubble);
 Owner->SceneResources.Add(Envelope);
 Owner->SceneResources.Add(Bough);
 Owner->SceneResources.Add(Gravel);
 Ground=BoxAt(V(0,0,-490),V(65000,65000,504),true);
 Ground->SetPhysMaterialOverride(Gravel);
 PackedDisplay=!Series&&!FParse::Param(FCommandLine::Get(),TEXT("WideVertices"));
 PrewarmCanvasMaterials();
 Read();Sky();Home();
 Workbench();
 for(int i=0;i<5;i++)FFileHelper::LoadFileToArray(MotionAudio[i],*Media(*FString::Printf(TEXT("motion%d.wav"),i)));
 for(int k=0;k<6;k++)FFileHelper::LoadFileToArray(Clink[k],*Media(*FString::Printf(TEXT("clink%d.wav"),k)));
 auto dust=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Look/M_Dust.M_Dust"));
 if(!PrepareMist())for(int j=0;j<64;j++){
  auto mi=UMaterialInstanceDynamic::Create(dust,Stage);
  Mesh* m=NewMesh(mi);Paint(m,{{0,-.5,.5},{0,.5,.5},{0,.5,-.5},{0,-.5,-.5}},{0,1,2,2,3,0},{C::White,C::White,C::White,C::White},{{0,0},{1,0},{1,1},{0,1}});
  m->SetVisibility(false);mi->SetVectorParameterValue(TEXT("Color"),C(.33f,.26f,.204f));
  DustCloud.Add(FStoneDust{m,mi});
 }

 if(ShotID==3||ShotID==14){
  auto accent=World->SpawnActor<APointLight>()->PointLightComponent;
  accent->SetMobility(EComponentMobility::Movable);
  accent->SetWorldLocation(W(421.2,4.8,148.3));
  accent->SetAttenuationRadius(915);accent->SetCastShadows(false);
  accent->SetIntensity(69000);accent->SetLightColor(C(1.,.916f,.81f));
 }
 FFileHelper::LoadFileToArray(Rumble,*Media(TEXT("fall.wav")));Camera(1.);for(auto& e:Bursts)Effects(e);
 FFileHelper::LoadFileToArray(Audio,*Media(TEXT("impact.wav")));
 MakeStorm();SetupPanel();PrepareCinders();
 // The older, precomposed hint strips are only needed by the archived
 // camera sequence or as a fallback if the optional UI atlas cannot load.
 TArray<uint8> hud;
 if(((Series&&ShotID==12)||(!UIReady&&!Series))&&FFileHelper::LoadFileToArray(hud,*Media(TEXT("overlay.bin")))){
  int j=0;while(j+8<hud.Num()){
   int wh[2];FMemory::Memcpy(wh,hud.GetData()+j,8);j+=8;
   int len=wh[0]*wh[1]*4;if(len<=0||len>hud.Num()-j)break;
   auto t=UTexture2D::CreateTransient(wh[0],wh[1],PF_B8G8R8A8,NAME_None,TConstArrayView64<uint8>(hud.GetData()+j,len));
   if(!t)continue;
   Owner->SceneResources.Add(t);t->SRGB=true;t->Filter=TF_Nearest;t->NeverStream=true;t->UpdateResource();Overlay.Add(t);j+=len;
  }
 }
 UE_LOG(LogTemp,Display,TEXT("BATCHED_VFX local=%d sky=%d"),int(Bursts[0].Sheets.Enabled),int(SkyBurst.Sheets.Enabled));
 if(Series){Quality=5;Detail=4;Extra=4;MaxBodies=1420;MaxSparks=340;}
 if(DualFilm){Quality=5;Detail=4;Extra=4;MaxBodies=900;MaxSparks=310;Opt.GuideMode=1;Opt.Shake=1;}
 Ready=true;
#if !WITH_EDITOR
 if(auto* viewport=World->GetGameViewport()){
  if(auto window=viewport->GetWindow();window.IsValid()){
   window->SetTitle(FText::FromString(TEXT("爆裂重构  |  BLAST RESET")));
  }
 }
#endif
 if(Playing&&FParse::Param(FCommandLine::Get(),TEXT("FreeView"))){FlightHome();ToggleFlight();}
 else if(Playing&&FParse::Param(FCommandLine::Get(),TEXT("FirstPerson")))SetWalking(true);
}



bool FTableau::Ray(V p,V dir,FTarget& pick){
 double depth=180000.;V normal=V::UpVector;int winner=-1,loose=-1;
 for(const auto& group:Batches){
  if(!group.FullBounds.IsValid||!FMath::LineBoxIntersection(group.FullBounds,p,p+dir*depth,dir*depth))continue;
  for(int k:group.Members){
   auto& tile=Tiles[k];if(tile.Data.Ind.IsEmpty())continue;
   if(SLRay(p,dir,tile.Bounds,tile.Data.Pt,tile.Data.Ind,depth,normal))winner=k;
  }
 }
 bool land=false;
 for(auto& entry:BasinTiles){
  auto& tile=entry.Value;
  if(SLRay(p,dir,tile.Box,tile.Display.Pt,tile.Display.Ind,depth,normal)){
   winner=-1;land=true;
  }
 }
 for(auto& it:Debris){
  auto& item=it.Value;FTransform xf=item.Body->GetComponentTransform();
  V n;
  if(SLRay(xf.InverseTransformPosition(p),xf.InverseTransformVectorNoScale(dir),item.LocalBounds,item.Geometry.Pt,item.Geometry.Ind,depth,n)){
   normal=xf.TransformVectorNoScale(n).GetSafeNormal();loose=it.Key;
  }
 }
 int family=loose>=0?Debris[loose].Tag:0;
 for(auto& batch:Piles){
  auto& bin=batch.Value;
  if(!FMath::LineBoxIntersection(bin.WorldBox,p,p+dir*depth,dir*depth))continue;
  for(int k:bin.Keys){
   auto& cached=Stock[k];
   if(SLRay(p,dir,cached.WorldBox,cached.Surface.Pt,cached.Surface.Ind,depth,normal)){
    loose=k;family=cached.Family;
   }
  }
 }
 if(loose<0&&winner>=0&&Tiles[winner].Tag==12&&p.Z+depth*dir.Z< -15.)winner=-1;
 if(winner<0&&loose<0&&!land){
  if(dir.Z>=-.00001)return false;
  depth=(14.-p.Z)/dir.Z;V q=p+dir*depth;
  if(!BasinTiles.IsEmpty())for(int j=0;j<3;++j){depth=(FloorAt(q)-p.Z)/dir.Z;q=p+dir*depth;}
  if(depth<0.||FMath::Abs(q.X)>25500||FMath::Abs(q.Y)>36000)return false;
  normal=V::UpVector;
 }
 pick.Pos=p+dir*depth;pick.Normal=normal;pick.Ray=dir;
 pick.Tag=loose>=0?family:winner>=0?Tiles[winner].Tag:12;
 pick.TileID=loose>=0?-1:winner;pick.BodyID=loose;
 pick.Wide=Wide;
 pick.Radius=Wide?(Size==0?770.:Size==1?1250.:1840.):(Size==0?175.:Size==1?365.:568.);
 return true;
}
bool FTableau::Pick(FVector2D mouse,FTarget& hit){
 V p,dir;
 if(!PC->DeprojectScreenPositionToWorld(float(mouse.X),float(mouse.Y),p,dir))return false;
 return Ray(p,dir,hit);
}
void FTableau::Carve(const FTarget& hit){
 const double begin=FPlatformTime::Seconds();
 WalkDirty=true;
 const int prev=Refractures;
 if(hit.Giant)CutBasin(hit);
 Ripple(hit);
 double woke=FPlatformTime::Seconds();
 TSet<int> changed;
 V centre=hit.Pos-hit.Normal*(hit.Radius*.105);
 double r=hit.Radius;
 FRandomStream shape(167+Shot*512+Hits*181);
 TArray<FCutHalf> planes;
 V ax,ay;hit.Normal.FindBestAxisVectors(ax,ay);
 auto plane=[&](V n,double lim){n.Normalize();planes.Add({n,V::DotProduct(centre,n)+lim});};
 for(int i=0;i<13;i++){
  double a=2.*PI*(i+shape.FRand()*.32)/13.;
  V unit=ax*cos(a)+ay*sin(a);
  plane(unit+hit.Normal*(shape.FRand()*.29-.14),r*(.789+shape.FRand()*.241));
  if(i%2==0){
   plane(.69*unit-.73*hit.Normal,r*(.69+shape.FRand()*.18));
   plane(.72*unit+.69*hit.Normal,r*.82);
  }
 }
 plane(-hit.Normal,.69*r);plane(hit.Normal,.83*r);
 FBox mask(centre-V(r*1.58),centre+V(r*1.58));
 TArray<FCutHalf> plate;
 if(hit.Giant){
  // A separate outline projects the dent onto the plinth even when the
  // selected surface is above it. The outer sides and bottom stay intact.
  mask.Min.Z=FMath::Min(mask.Min.Z,-540.);
  for(int j=0;j<20;j++){
   double a=j*PI*.1;V side(cos(a),sin(a),0);
   plate.Add({side,side.Dot(hit.Pos)+r*(.865+.018*cos(7*a))});
  }
  plate.Add({V::UpVector,109.});plate.Add({-V::UpVector,527.});
 }
 // One job per intersecting visual panel. Workers have read-only access
 // to the scene. Object creation, graph changes and Chaos stay on the game thread.
 struct FPanelCut{int Id=-1;FSurface Next;TUniquePtr<FSurface> Thin;TArray<FCutFace> Cut;};
 TArray<FPanelCut> jobs;
 for(const auto& group:Batches){
  if(!group.FullBounds.IsValid||!mask.Intersect(group.FullBounds))continue;
  for(int id:group.Members){
   const auto& tile=Tiles[id];
   if(!tile.Live()||!mask.Intersect(tile.Bounds))continue;
   if(tile.Saved&&!tile.Role&&tile.Data.Ind.Num()>tile.Saved->Ind.Num()*3+46000)continue;
   if(tile.Bounds.ComputeSquaredDistanceToPoint(centre)>r*r*1.97&&
       !(hit.Giant&&!tile.Role&&tile.Bounds.Min.Z<109.))continue;
   jobs.AddDefaulted_GetRef().Id=id;
  }
 }
 jobs.Sort([](const FPanelCut& a,const FPanelCut& b){return a.Id<b.Id;});
 double ready=FPlatformTime::Seconds();
 FRandomStream pattern=shape;
 auto run=[&](int job){
  auto& work=jobs[job];
  auto& tile=Tiles[work.Id];const auto& d=tile.Data;
  auto& out=work.Next;auto& removed=work.Cut;
  FRandomStream noise(39107u*uint32(work.Id)+uint32(pattern.GetCurrentSeed()));
  TArray<FCutFace> kept;
  out.Pt.Reserve(d.Pt.Num());out.Norm.Reserve(d.Norm.Num());out.Col.Reserve(d.Col.Num());out.Ind.Reserve(d.Ind.Num());
  const int offset=removed.Num();TArray<int32> reindex;reindex.Init(-1,d.Pt.Num());
  auto original=[&](int v){
   int& loc=reindex[v];if(loc<0)loc=out.Add(d.Vertex(v));out.Ind.Add(loc);
  };
  for(int k=0;k<d.Ind.Num();k+=3){
   int i=d.Ind[k],j=d.Ind[k+1],l=d.Ind[k+2];
   FBox tri(ForceInit);tri+=d.Pt[i];tri+=d.Pt[j];tri+=d.Pt[l];
   const bool terrain=hit.Giant&&!tile.Role&&tri.Max.Z<=109.&&tri.Min.Z> -530.;
   if((!terrain&&(tile.Tag==12&&tri.Min.Z< -18.))||!tri.Intersect(mask)||
      (!terrain&&d.Col[i].A<.0001f&&d.Col[j].A<.0001f&&d.Col[l].A<.0001f)){original(i);original(j);original(l);continue;}
   int was=removed.Num();kept.Reset();
   SLSubtract({d.Vertex(i),d.Vertex(j),d.Vertex(l)},terrain?plate:planes,kept,removed);
   if(removed.Num()==was){original(i);original(j);original(l);continue;}
   auto burn=[&](FCutV v){
    double nearest=1e7;
    for(const auto& planeDef:planes)nearest=FMath::Min(nearest,FMath::Abs(V::DotProduct(v.P,planeDef.Axis)-planeDef.Limit));
    if(nearest<.001&&V::DistSquared(v.P,centre)<r*r*1.47){
     v.C=v.C*float(.156+noise.FRand()*.18);v.C.A=1;
    }
    return v;
   };
   for(auto& f:kept)out.Tri(burn(f.A),burn(f.B),burn(f.C));
  }
  if(removed.Num()==offset){out=FSurface();return;}
  if(auto* src=Batches[tile.Batch].Far.Get()){
   work.Thin=MakeUnique<FSurface>();
   CutFoliage(*src,*work.Thin,planes,mask);
  }
  // Retain shallow, scorched sub-surfaces under paving. The fragments come
  // directly from the clipped triangles and remain pickable on subsequent cuts.
  if(!hit.Giant&&!tile.Role&&tile.Tag!=15&&tile.Tag!=16&&centre.Z<r*1.13){
   auto earth=[&](FCutV q){
    V p=q.P;
    float d=float(sat(V::Dist2D(p,centre)/r));
    float n=FMath::PerlinNoise2D(FVector2D(p.X*.013,p.Y*.013));
    float c=(.064f+.101f*d*d+n*.048f);
    q.C=C(c*1.06f,c*.921f,c*.80f,0.f); // Ground already exposed, never cut the same surface again.
    q.P.Z=FMath::Max(-17.,q.P.Z-(3.+(1.-d)*6.+n*2.7));
    q.N=V(n*.19,-n*.148,1.).GetSafeNormal();
    return q;
   };
   for(int m=offset;m<removed.Num();m++){
    auto& cut=removed[m];double low=FMath::Min3(cut.A.P.Z,cut.B.P.Z,cut.C.P.Z);
    double high=FMath::Max3(cut.A.P.Z,cut.B.P.Z,cut.C.P.Z);
    if(high>40.||low< -14.||high-low>6.)continue;
    if(FMath::Abs((cut.B.P-cut.A.P).Cross(cut.C.P-cut.A.P).Z)<15.)continue;
    auto a=earth(cut.A),b=earth(cut.B),c=earth(cut.C);
    if(high-low<.08 && V::DistSquared(a.P,b.P)>615.*615.){
     auto core=earth({(cut.A.P+cut.B.P+cut.C.P)/3.,V::UpVector,C::White});
     core.C=core.C*.53f;
     out.Tri(a,b,core);out.Tri(b,c,core);out.Tri(c,a,core);
    }else out.Tri(a,b,c);
   }
  }
  // Lay broken reveal faces only along the new contour, not a decal over the wall.
  int edges=0;
  for(int i=offset;i<removed.Num()&&edges<(tile.Role?94:tile.Tag==15||tile.Tag==16?17:68);i++){
   const auto& f=removed[i];FCutV vs[]={f.A,f.B,f.C};
   for(int j=0;j<3;j++){
    V u=vs[j].P,v=vs[(j+1)%3].P;
    if((v-u).SizeSquared()<(tile.Role?6.:91.))continue;
    for(const auto& planeDef:planes){
     if(FMath::Abs(u.Dot(planeDef.Axis)-planeDef.Limit)>.003||FMath::Abs(v.Dot(planeDef.Axis)-planeDef.Limit)>.003)continue;
     V front=vs[j].N.GetSafeNormal(); if(front.Dot(hit.Normal)<.33)break;
     V wall=-planeDef.Axis;
     int strips=FMath::Clamp(FMath::CeilToInt((v-u).Size()/35.),1,20);
     for(int t=0;t<strips;t++){
      V a=FMath::Lerp(u,v,t/double(strips)),b=FMath::Lerp(u,v,(t+1.)/strips);
      V mid=(a+b)*.5+wall*noise.FRandRange(3.f,19.f)-front*noise.FRandRange(6.f,26.f);
      V A=a-front*40,B=b-front*40;
      C c=C(.22f,.173f,.122f)*noise.FRandRange(.38f,1.14f);
      out.Tri({a,wall,c},{b,wall,c},{mid,wall,c*.7f});
      out.Tri({a,wall,c},{mid,wall,c*.64f},{A,wall,c*.35f});
      out.Tri({mid,wall,c},{b,wall,c*.61f},{B,wall,c*.4f});
      out.Tri({A,wall,c*.26f},{mid,wall,c*.62f},{B,wall,c*.4f});
     }
     edges++;break;
    }
   }
  }
 };
 if(jobs.Num()<3){for(int j=0;j<jobs.Num();j++)run(j);}
 else ParallelFor(jobs.Num(),run,EParallelForFlags::Unbalanced);
 double sliced=FPlatformTime::Seconds();
 TArray<FCutFace> removed;
 int dirty=0,capacity=0;
 for(const auto& result:jobs)capacity+=result.Cut.Num();
 removed.Reserve(capacity);
 for(auto& result:jobs){
  if(result.Cut.IsEmpty())continue;
  const int id=result.Id;
  auto& tile=Tiles[id];auto& out=result.Next;
  int offset=removed.Num();removed.Append(MoveTemp(result.Cut));
  if(tile.Role){
   Attach(tile.Tag);changed.Add(tile.Tag);
   double amount=0.;
   for(int z=offset;z<removed.Num();z++){
    auto& cut=removed[z];
    amount+=(cut.B.P-cut.A.P).Cross(cut.C.P-cut.A.P).Size()*.5;
   }
   tile.Strength=sat(tile.Strength-amount/FMath::Max(tile.Area,4.));
   // Large liberated pieces keep their original mesh, break at the contact
   // and survive. Only material at the very centre turns entirely into fines.
   if((tile.Strength<.27||!out.Ind.Num())&&tile.Core.GetExtent().GetMax()>61.&&
      (V::Dist(tile.Core.GetCenter(),centre)>r*.33||shape.FRand()<.61)){
    Unseat(id,hit,true);dirty++;continue;
   }
  }
  if(result.Thin){
   auto& bin=Batches[tile.Batch];
   if(!bin.Pristine)bin.Pristine=MoveTemp(bin.Far);
   bin.Far=MoveTemp(result.Thin);
  }
  tile.Hold();tile.Data=MoveTemp(out);tile.Commit();tile.ImpactCount++;
  Batches[tile.Batch].Dirty=true;dirty++;
  if(tile.Role){
   if(!tile.Data.Ind.Num()){Unpin(tile);Houses[tile.Tag].Lost++;}
   else if(tile.Strength<.66)Unseat(id,hit,true);
   else Fixture(id);
  }
 }
 for(int g:changed){CutSeams(g,planes,mask);Supports(g,hit);}
 double staged=FPlatformTime::Seconds();Flush();double uploaded=FPlatformTime::Seconds();Shake=Time;Hits++;Touches+=dirty;
 if(removed.Num())Breakup(hit,removed);
 else if(hit.BodyID>0)ContactDust(hit.Pos,.84);
 LastCarve+=(FPlatformTime::Seconds()-begin)*1000.;
 if(Verify)UE_LOG(LogTemp,Display,TEXT("DIG_TIME count=%d jobs=%d wake=%.2f prep=%.2f slice=%.2f graph=%.2f upload=%.2f small=%.2f"),
 Hits,jobs.Num(),(woke-begin)*1000.,(ready-woke)*1000.,(sliced-ready)*1000.,(staged-sliced)*1000.,(uploaded-staged)*1000.,(FPlatformTime::Seconds()-uploaded)*1000.);
 UE_LOG(LogTemp,Display,TEXT("DIG %d frame=%d tag=%d body=%d surfaces=%d fragments=%d queued=%d splitAgain=%d cost=%.2f"),Hits,Frame,hit.Tag,hit.BodyID,dirty,removed.Num(),Pending.Num(),Refractures-prev,(FPlatformTime::Seconds()-begin)*1000.);
}
void FTableau::Breakup(const FTarget& hit,const TArray<FCutFace>& faces){
 // Sample the actual surface fragments. Choose the colour at each sample,
 // then generate rough backs and let independent rigid bodies fall.
 TArray<double> sums;double total=0.;
 for(const auto& f:faces){
  double weight=(f.B.P-f.A.P).Cross(f.C.P-f.A.P).Size();
  total+=FMath::Min(weight,48500.);sums.Add(total);
 }
 if(total<.1)return;
 int count=FMath::Clamp(int(sqrt(total)/17),5,hit.Wide?9+Detail*5:7+Detail*4);
 if(hit.Automatic&&VisualCount()>(ShaderGrains&&Extra>=3?2:1)*MaxSparks*.84)count=FMath::Min(count,8+Detail*3);
 if(ShaderGrains){
  const int rigid=hit.Automatic&&BusyCount>MaxBodies*.21?1:hit.Wide?2+Detail:1+Detail/2;
  int full=Debris.Num()<MaxBodies*.84&&Structure(hit.Tag)?FMath::Min(count,rigid):0;
  EmitCinders(hit,faces,sums,count-full);count=full;
 }
 for(int j=0;j<count;j++){
  int p=FMath::Clamp(Algo::LowerBound(sums,total*Seed.FRand()),0,faces.Num()-1);
  if(Grit.Num()<84)Grit.Add({hit,faces[p],j});
 }
}
void FTableau::ProcessGrit(){
 int count=FMath::Min(Grit.Num(),Series?38:Detail<=1?4:7);
 for(int i=0;i<count;i++){
  auto& task=Grit[i];auto& f=task.Face;int j=task.Index;auto& hit=task.Event;
  double k=Seed.FRand(),h=(1-k)*Seed.FRand();
  V pos=f.A.P*k+f.B.P*h+f.C.P*(1-k-h);
  V n=hit.Normal;
  double sz=FMath::Min(435.,hit.Radius)*(.011+.082*pow(Seed.FRand(),2.2));if(j<5)sz*=1.43;
  V e=V(sz,sz*(.56+.67*Seed.FRand()),sz*(.24+.36*Seed.FRand()));
  pos+=n*(e.Z+6.);pos.Z=FMath::Max(pos.Z,FloorAt(pos)+1.+e.GetMax());
  int rigid=hit.Automatic&&BusyCount>MaxBodies*.21?1:hit.Wide?2+Detail:1+Detail/2;
  if(j<rigid&&Debris.Num()<MaxBodies*.84&&hit.Tag>0&&Structure(hit.Tag)){
   FSurface aggregate;
   V ext=V(1.,.73,.615)*FMath::Clamp(sz*1.97,13.,52.);
   C shade=FMath::Lerp(f.A.C,C(.448f,.383f,.35f),float(.46+Seed.FRand()*.53));
   SLShard(Seed.RandRange(1,1700000),ext,shade,aggregate.Pt,aggregate.Ind,aggregate.Norm,aggregate.Col);
   V motion=n*(127.+Seed.FRand()*320.)+V(0,0,131.)+Seed.VRand()*241.;
   FQuat q=FQuat(n,Seed.FRand()*PI*2.)*FQuat::FindBetweenNormals(V::UpVector,n);
   SpawnPiece(MoveTemp(aggregate),FTransform(q,pos),hit.Tag,5,2,motion,Seed.VRand()*179.);
   continue;
  }
  if(ShaderGrains)continue;
  auto body=BoxAt(pos,(e*.71).ComponentMax(V(2)));
  auto piece=NewMesh(Stone,body);piece->SetCastShadow(false);
  // Decorative grains still strike the ground, walls and parked piles.
  // They do not wake the structural bodies or collide with one another.
  if(!Series)body->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Ignore);
  FSurface g;
  SLShard(Seed.RandRange(1,1700000),e,f.A.C,g.Pt,g.Ind,g.Norm,g.Col);
  piece->CreateMeshSection_LinearColor(0,g.Pt,g.Ind,g.Norm,{},g.Col,{},false,false);
  FQuat q=FQuat(n,Seed.FRand()*PI*2.)*FQuat::FindBetweenNormals(V::UpVector,n);
  body->SetWorldRotation(q);
  body->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);body->SetSimulatePhysics(true);
  body->SetMassOverrideInKg(NAME_None,1.4f,true);body->SetLinearDamping(.31f);body->SetAngularDamping(.52f);
  auto radial=(pos-hit.Pos).GetSafeNormal();double gain=j%4==0?.27:1.;
  V v=(n*(320+745*Seed.FRand())+radial*(155+534*Seed.FRand())+Seed.VRand()*260+V(0,0,132))*gain;
  body->SetPhysicsLinearVelocity(v);body->SetPhysicsAngularVelocityInDegrees(Seed.VRand()*(198+537*Seed.FRand()));
  Chips.Add({body,piece,Time});
 }
 if(count)Grit.RemoveAt(0,count,EAllowShrinking::No);
}

void FTableau::Effects(FRupture& fx){
 SetupSheet(fx.Sheets,false);
 auto& Flash=fx.Flash;auto& Puffs=fx.Puffs;auto& Slug=fx.Slug;
 auto point=World->SpawnActor<APointLight>();Flash=point->PointLightComponent;Flash->SetMobility(EComponentMobility::Movable);Flash->SetCastShadows(false);Flash->SetLightColor(C(1,.31f,.055f));Flash->SetAttenuationRadius(2280);Flash->SetIntensity(0);
 auto roll=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Look/M_Roll.M_Roll"));
 UMaterialInterface* tex[3]={LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Look/M_Blaze.M_Blaze")),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Look/M_Dust.M_Dust")),LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Look/M_Light.M_Light"))};
 for(int kind=0;kind<7;kind++){
  const int num[]={13,19,31,47,8,1,6};for(int j=0;j<num[kind];j++){
   const bool baked=roll&&kind==0&&(j%3!=0);
   UMaterialInstanceDynamic* mi=nullptr;Mesh* m=nullptr;
   if(!fx.Sheets.Enabled){
   mi=UMaterialInstanceDynamic::Create(baked?roll:tex[(kind==0||kind==6)?0:(kind<=2?1:2)],Stage);
   m=NewMesh(mi);Paint(m,{{0,-.5,.5},{0,.5,.5},{0,.5,-.5},{0,-.5,-.5}},{0,1,2,2,3,0},{C::White,C::White,C::White,C::White},{{0,0},{1,0},{1,1},{0,1}});
   m->SetVisibility(false);}
   double a=j*2.399963,b=Seed.FRand(),r=.16+Seed.FRand()*.84;
   Puffs.Add(FPuff{m,mi,V(cos(a)*r,sin(a)*r,Seed.FRand()),b,Seed.FRand()*360,kind,baked});
  }
 }
 Slug=NewMesh(Hot);TArray<V> pts;TArray<int32> ii;TArray<C> cols;
 double x[]={-205,-147,-136,-124,-107,-100,-93,-6,39,73,93},radius[]={3,24,29,29,29,29,28,28,23,12,1};
 for(int j=0;j<11;j++)for(int i=0;i<=24;i++){
  double a=PI*i/12;pts.Add(V(x[j],cos(a)*radius[j],sin(a)*radius[j]));
  C c=j<2?C(85,22,1):j==4||j==5?C(3,.9f,.1f):C(.075f,.061f,.044f)*(1.2+sin(a));cols.Add(c);
  if(j&&i){int n=pts.Num()-1;ii.Append({n,n-1,n-26,n,n-26,n-25});}
 }
 Paint(Slug,pts,ii,cols);Slug->SetVisibility(false);
}

void FTableau::Fire(FTarget spot){
 spot.Automatic=Injecting&&!Series;
 Preload(spot);
 auto& fx=Bursts[Shot++%7];
 if(!fx.Cut&&fx.Start>0&&Time<fx.Start){
  if(fx.Spot.Crown)Spectacle(fx.Spot);
  Carve(fx.Spot);if(fx.Auto)StormDone++;
 }
 fx.Spot=spot;fx.Start=Time+.245;fx.Cut=false;fx.Auto=Injecting;
 if(auto* item=Debris.Find(spot.BodyID)){
  FTransform pose=item->Body->GetComponentTransform();
  fx.Anchor=pose.InverseTransformPosition(spot.Pos);
  fx.AxisLocal=pose.InverseTransformVectorNoScale(spot.Normal);
 }
 V across=FRotator(0,Yaw,0).RotateVector(V(0,-1,0));
 fx.Launch=spot.Pos-spot.Ray*FMath::Min(3300.,V::Dist(Eye,spot.Pos)*.52)+across*FMath::Min(960.,Distance*15)+V(0,0,FMath::Min(850.,Distance*11));
 if(spot.Handheld){
  const V from=Eye+WalkDirection.RotateVector(V(88.,11.,-10.));
  fx.Launch=V::DistSquared(Eye,spot.Pos)>122.*122.?from:Eye;
 }
 LastTap=Time;
 fx.StopSound();
 if(!Demo&&Audio.Num()>74000){
  auto wave=NewObject<USoundWaveProcedural>(Stage);
  wave->SetSampleRate(48000);wave->NumChannels=1;wave->Duration=5.245f;wave->bLooping=false;wave->SoundGroup=SOUNDGROUP_Effects;
  const int skip=44+72480;
  wave->QueueAudio(Audio.GetData()+skip,Audio.Num()-skip);
  fx.Player=UGameplayStatics::SpawnSound2D(World,wave,.72f*Volume,1,0,nullptr,false,false);
 }
}
void FTableau::Fx(FRupture& fx,double t){
 const auto& spot=fx.Spot;
 V origin=spot.Pos,N=spot.Normal;
 V U=V::UpVector.Cross(N).GetSafeNormal();
 if(U.IsNearlyZero())U=V(0,1,0);
 V B=N.Cross(U);
 if(B.Z<0)B=-B;
 V dest=origin+N*41;
 double factor=spot.Giant?3.55+.57*spot.Grade:spot.Wide?FMath::Clamp(spot.Radius/475.,1.54,2.87):spot.Radius/365.;
 V ray=(origin-fx.Launch).GetSafeNormal();
 V head=FMath::Lerp(fx.Launch,origin,sat(1.+t/.245));
 bool flying=t>=-.245&&t<0.;
 // At ground level the camera can be almost inside the old aerial glow.
 // Keep trails behind the projectile and outside the near view volume.
 const double eyeDist=MouseLook()?FMath::Max(1.,V::Dist(Eye,origin)):0.;
 const double exposure=MouseLook()?FMath::Clamp(eyeDist/(1650.*factor),.11,1.):1.;
 fx.Slug->SetVisibility(flying);
 if(flying){fx.Slug->SetWorldScale3D(spot.Handheld?V(.119,.134,.134):spot.Wide?V(1.62,1.05,1.05):V(.72));fx.Slug->SetWorldLocationAndRotation(head,ray.Rotation());}
 fx.Flash->SetWorldLocation(flying?head:dest+N*203.+V(0,0,55));
 double envelope=t<0?0.:exp(-6.1*t)+.047*exp(-1.42*t)*(1.12+.35*cos(t*41)+.28*sin(t*18));
 fx.Flash->SetIntensity(flying?(spot.Handheld?1300.f:16000.f):float(envelope*890000*factor*exposure*(QuietFlash?.19:1.)*(Extra>0?1.:.3)));
 FSheetSet* side=BRecording?fx.SideSheets.Get():nullptr;
 const V alternate=side?BCamera->GetComponentLocation():V::ZeroVector;
 int number=0;
 for(auto& p:fx.Puffs){
  double r=p.Rand,age=t-r*.108,size=0,alpha=0,aspect=1,spin=p.Spin,anim=-1;
  C color=C::Black;V pos=dest,d=p.A;
  int n=number++;
  if((Extra==0&&n%3!=0&&p.Kind!=5)||(Extra==1&&n%2&&p.Kind!=5)||(Extra==2&&n%5==2)){
   if(p.Card&&p.Card->IsVisible())p.Card->SetVisibility(false);continue;
  }
  if(p.Kind==0&&age>0&&age<1.46){
   double life=age/(.53+r*.92),rise=1-exp(-age*10.);
   size=(342+502*r)*rise*(1+.29*age);
   pos+=(N*(185.+d.Z*166)+U*d.X*408+B*d.Y*322)*rise+V(0,0,242+d.Z*422)*age;
   alpha=smooth((1.-life)*1.45)*.93;
   color=C(1.35f,.96f,.74f)*float(.58+4.02*exp(-age*4.8));spin+=age*27;
   anim=sat(life*.93+.04*r);
  }else if((p.Kind==1||p.Kind==2)&&t>=0&&t<5.6){
   V local(0,0,0);
   LocalDust(p.Kind,t,r,p.Spin,d,local,size,alpha,color,spin);
   double scale=p.Kind==1?9.55:19.6;
   pos+=(-N*local.X+U*local.Y+V(0.,0.,local.Z))*scale;
   size*=scale*1.68;alpha=FMath::Min(1.,alpha*1.32);
   if(p.Kind==1&&r<.52&&t>.29&&t<5.){
    double lift=t-.29;
    pos=origin+N*(63+lift*45)+U*437*d.Y+V(0,0,-95+d.Z*255+lift*(113.+143*r));
    size=(210+lift*127)*(1.3+d.Z*.74);alpha=.48*smooth(lift*2)*smooth((4.68-lift)/2.66);color=C(.093f,.078f,.072f);spin+=14*lift;
   }
  }else if(p.Kind==3&&age>0&&age<1.72){
   V vel=(N*(360+857*d.Z)+U*(1210*d.Y)+B*(1180*d.X)+V(0,0,245))*(.53+r);
   pos+=vel*age+V(0,0,-617*age*age);
   alpha=smooth((1.48-age)/.96);color=C(57,16,1.4f);size=4.4+9.2*r;aspect=3.2+4.8*r;
   V rel=(Eye-pos).Rotation().UnrotateVector(vel-V(0,0,1234*age));spin=FMath::RadiansToDegrees(atan2(rel.Y,rel.Z));
  }else if(p.Kind==4&&flying){
   int k=n-110;
   if(spot.Handheld){
    const double scale=smooth((V::Dist(fx.Launch,head)-k*29.)/104.);
    pos=head-ray*(19.+k*24.);
    size=(28.+k*2.7)*scale;alpha=.49*(1.-k/8.)*scale;
    color=FMath::Lerp(C(9.5f,2.76f,.33f),C(.75f,.44f,.27f),float(k)/7.f);
    if((pos-Eye).Dot(ray)<80.)alpha=0.;
   }else{
    pos=head-ray*(spot.Wide?(280+k*105):(122+k*48));size=spot.Wide?235.-21*k:113.-9*k;alpha=.68*(1.-k/8.);color=C(22,4,.16f);
   }
  }else if(p.Kind==5&&t>=0&&t<.6){
   alpha=exp(-25.*t)*(QuietFlash?.045:1.)*(MouseLook()?.36:1.);
   size=MouseLook()?FMath::Min(1260.,eyeDist*.947/factor):1830.;
   color=C(8,3.8f,.84f);pos+=N*(MouseLook()?36:207);
  }else if(p.Kind==6&&t>=0&&t<4.65){
   age=t-.16*r;
   double f=.5+.19*sin(t*15+r*50)+.18*sin(t*26+p.Spin);
   pos=origin+N*(24.+28*d.X)+U*(311*d.Y)+B*(-228.+146*d.Z)+V(0,0,25*f);
   size=(121+143*r)*(.68+f*.48);aspect=1.55+.94*f;spin=14*sin(t*4+p.Spin);
   alpha=smooth(t*2.7)*smooth((3.86-age)/2.63)*(.47+.29*f);
   color=C(3.4f,1.36f,.87f)*float(.38+f);anim=.5-.49*cos(t*3.1+r*9.);
  }
  if(MouseLook()&&!flying&&(p.Kind==0||p.Kind==6)){
   alpha*=.71+.29*exposure;
   color*=float(.83+.17*exposure);
  }
  if(alpha<.005||size<=1){if(p.Card&&p.Card->IsVisible())p.Card->SetVisibility(false);continue;}
  if(!flying){pos=origin+(pos-origin)*factor;size*=factor;pos.Z=FMath::Max(36.+r*48.,pos.Z);}
  if(anim>=0){
   if(p.Rolling){alpha*=.835;color*=1.23f;spin+=p.Rand*54.-26.;}
   if(p.Ink)Flicker(p.Ink,anim,p.Rolling);
  }
  FRotator face=(Eye-pos).Rotation();face.Roll=spin;
  if(fx.Sheets.Enabled){
   int style=(p.Kind==0||p.Kind==6)?(p.Rolling?3:2):p.Kind<=2?0:1;
   fx.Sheets.Push(style,origin,Eye,pos,face,size,size*aspect,color,alpha,anim);
   if(side){
    // Positions, radiance and the animation clock are shared. Recompute
    // alignment, trail rotation and transparency order for the other eye.
    FRotator turn=(alternate-pos).Rotation();
    if(p.Kind==3){
     V speed=(N*(360+857*d.Z)+U*(1210*d.Y)+B*(1180*d.X)+V(0,0,245))*(.53+r);
     V local=turn.UnrotateVector(speed-V(0,0,1234*age));
     turn.Roll=FMath::RadiansToDegrees(atan2(local.Y,local.Z));
    }else turn.Roll=spin;
    side->Push(style,origin,alternate,pos,turn,size,size*aspect,color,alpha,anim);
   }
   continue;
  }
  p.Card->SetWorldLocationAndRotation(pos,face);p.Card->SetWorldScale3D(V(1,size,size*aspect));
  p.Ink->SetVectorParameterValue(TEXT("Color"),color);p.Ink->SetScalarParameterValue(TEXT("Opacity"),float(alpha));p.Card->SetVisibility(true);
 }
 fx.Sheets.Finish(origin);
 if(side)side->Finish(origin);
}
void FTableau::Reset(){
 TrimAudio(true);RetireCinders(true);ResetStock();if(!Infinite){Wave.Reset();TestSeries=false;}Contacts.Reset();Pending.Reset();
 SkyBurst.Start=-100.;UpdateStorm();ResetLand();WalkDirty=true;WalkHeld=false;
 if(WalkReady){GroundReset();ParkControls();}
 TArray<int> keys;Debris.GenerateKeyArray(keys);
 for(int id:keys)ErasePiece(id);
 for(auto& b:Tiles){
  Unpin(b);b.Neighbours.Reset();b.Queued=false;b.Strength=1.;b.ImpactCount=0;b.Root=false;b.Connected=false;
 }
 for(auto& h:Houses){h.Active=false;h.Seams.Reset();h.Lost=0;h.Severed=0;}
 for(auto& cloud:DustCloud){cloud.Start=-100;cloud.Card->SetVisibility(false);}
 for(auto& b:Bursts){
  b.StopSound();
  b.Cut=true;b.Start=-100;b.Flash->SetIntensity(0);b.Slug->SetVisibility(false);
  b.Sheets.Hide();for(auto& p:b.Puffs)if(p.Card)p.Card->SetVisibility(false);
 }
 for(auto& c:Chips){c.Model->DestroyComponent();c.Body->DestroyComponent();}
 Pending.Reset();Chips.Reset();int restored=0;
 for(auto& bin:Batches)if(bin.Pristine){bin.Far=MoveTemp(bin.Pristine);bin.Dirty=true;}
 for(auto& v:Tiles)if(v.Saved){
  v.Data=MoveTemp(*v.Saved);v.Saved.Reset();v.Commit();Batches[v.Batch].Dirty=true;restored++;
 }
 UE_LOG(LogTemp,Display,TEXT("RESTORE clicks=%d restored=%d remaining=%d"),Hits,restored,Chips.Num());
 Flush();Shake=-90;Hits=0;Touches=0;Shot=0;
 Recovered=RestCount=Woken=RestEvents=FloorHits=StackHits=CutTotal=Refractures=DirectSplits=DynamicMade=ConvexMade=Secondary=ImpactSounds=0;
 NextAudio=NextDust=NextThud=Time;

}



void FTableau::Home(){
 Yaw=-8;Pitch=48;Range=Distance=694.;Goal=Look=W(332,0,231);
}
void FTableau::Camera(double dt){
 if(Flying()){FlyStep(dt);return;}
 if(OnFoot()){
  WalkStep(dt);
  const double k=Opt.Shake?(Opt.Shake==1?.39:1.):0.;
  const double angle=FMath::Max(0.,Time-WalkFired);
  const double recoil=1.8*exp(-angle*12.)*sin(FMath::Min(PI,angle*22.));
  const double sway=k*StepMotion*(1.-AimBlend);
  Eye=V(Walker.X,Walker.Y,FootHeight+163.+sin(StrideAngle*2.)*1.45*sway-k*LandDip);
  WalkDirection=FRotator(WalkPitch+k*recoil,WalkYaw,.22*sway*sin(StrideAngle));
  Fov=85.-20.*AimBlend+k*SprintMix*4.8;
  Cam->SetActorLocationAndRotation(Eye,WalkDirection);Cam->GetCameraComponent()->SetFieldOfView(float(Fov));PC->SetViewTarget(Cam);
  UpdateLauncher(dt);if(WalkHeld&&Time>=NextMissScan)LaunchRocket();return;
 }
 double lerp=1-exp(-dt*14.);
 Distance=FMath::Lerp(Distance,Range,lerp);Look=FMath::Lerp(Look,Goal,lerp);
 V at=Look;Eye=Look-FRotator(-Pitch,Yaw,0).Vector()*Distance*100.;
 Eye.Z=FMath::Max(120.,Eye.Z);
 double t=Time-Shake;
 if(t>=0&&t<.77&&Opt.Shake>0){
  double m=FMath::Min(19.,Distance*.25)*exp(-6.8*t)*(Opt.Shake==1?.33:1.);
  at+=V(0,cos(57*t)*m,sin(68*t)*m);
 }
 Cam->SetActorLocationAndRotation(Eye,(at-Eye).Rotation());Cam->GetCameraComponent()->SetFieldOfView(float(Fov));PC->SetViewTarget(Cam);
}
void FTableau::Key(FKey key,EInputEvent evt){
 if(!Ready)return;
 const bool press=(evt==IE_Pressed||evt==IE_DoubleClick);
 if(!press&&evt!=IE_Released)return;
 if(press)WakeInput();
 if(PanelKey(key,press))return;
 if(press&&key==EKeys::V){SetWalking(!MouseLook());return;}
 if(press&&key==EKeys::G){ToggleFlight();return;}
 if(WalkKey(key,press))return;
 if(key==EKeys::LeftMouseButton||key==EKeys::RightMouseButton){
  bool isLeft=key==EKeys::LeftMouseButton;
  if(press){Prev=Down=Mouse;Dragged=false;Left=isLeft;Right=!isLeft;}
  else{
   if(isLeft&&Left&&!Dragged&&(Mouse-Down).SizeSquared()<30.){
    const int m=FMath::Max(14,Height/42);
    if((Series||!UIReady)&&!Hidden&&Mouse.X>=m&&Mouse.Y>=m&&Mouse.X<=ModeRect.X&&Mouse.Y<=ModeRect.Y){
     Left=false;Key(EKeys::Tab,IE_Pressed);return;
    }
    FTarget spot;
    if(Mode==2||Pick(Mouse,spot))ClickAt(spot);
    UE_LOG(LogTemp,Display,TEXT("POINTER_CLICK at %.0f %.0f tag=%d"),Mouse.X,Mouse.Y,spot.Tag);
   }
   if(Dragged)UE_LOG(LogTemp,Display,TEXT("CAMERA_DRAG left=%d yaw=%.2f pitch=%.2f"),int(isLeft),Yaw,Pitch);
   if(isLeft)Left=false;else Right=false;
  }
  return;
 }
 if(!press)return;
 if(key==EKeys::Escape){UKismetSystemLibrary::QuitGame(World,PC,EQuitPreference::Quit,false);return;}
 if(key==EKeys::Tab||key==EKeys::Q){
  CycleMode(key==EKeys::Tab?1:-1);
 }
 if(key==EKeys::B){
  FTarget spot;
  if(Verify)Pick(Mouse,spot);
  StartWave(spot);
 }
 if(key==EKeys::N){
  FTarget site;if(MouseLook()?Ray(Eye,Flying()?FRotator(FlightPitch,FlightYaw,0.).Vector():WalkDirection.Vector(),site):(Pick(Mouse,site)||Pick(FVector2D(Width*.5,Height*.5),site))){
   GrandEffect(site);
  }
 }
 if(key==EKeys::H){Hidden=!Hidden;if(!Hidden)GuideUntil=Time+6.;}
 if(key==EKeys::R)Reset();
 if(key==EKeys::Home)Home();
 if(key==EKeys::One||key==EKeys::Two||key==EKeys::Three)Size=key==EKeys::One?0:(key==EKeys::Two?1:2);
 if(key==EKeys::MouseScrollUp||key==EKeys::MouseScrollDown||key==EKeys::F||key==EKeys::SpaceBar){
  FTarget p;bool valid=Pick(Mouse,p);
  if(key==EKeys::F){
   if(valid){Goal=p.Pos;Range=FMath::Clamp(Range*.62,23.,75.);}
  }else if(key==EKeys::SpaceBar){if(valid)ClickAt(p);}
  else{
   double want=FMath::Clamp(Range*(key==EKeys::MouseScrollUp?.804:1./.804),6.,990.);
   if(valid&&want<Range)Goal=FMath::Lerp(Goal,p.Pos,1.-want/Range);
   Range=want;
   UE_LOG(LogTemp,Display,TEXT("WHEEL distance %.2f"),Range);
  }
 }
}
#include "Production.inl"
#include "Director.inl"
#include "LiveBench.inl"
#include "WalkTrial.inl"
#include "MovementTrial.inl"
void FTableau::Run(float dt){
 if(!Ready)return;
 const double frameStart=FPlatformTime::Seconds();
 if(Menu&&!TestMode&&!WalkTest){
  float mx,my;
  if(PC->GetMousePosition(mx,my)){
   if((Mouse-FVector2D(mx,my)).SizeSquared()>.1)Navigating=0;
   Mouse=FVector2D(mx,my);
  }
  if(Confirm&&frameStart>=AskUntil)AcceptScreen(false);
  return;
 }
 Monitor(frameStart);Power();ManageIdle(frameStart);if(!Standby)ScaleController(frameStart);
 Frame++;Time+=FMath::Min(.09f,dt);
 if((Verify||Series)&&Frame%180==0&&Frame>0)Profile();
 PC->GetViewportSize(Width,Height);
 if(!Demo&&!MouseLook()){
  float x,y;

#if WITH_EDITOR
  static bool inject=FParse::Param(FCommandLine::Get(),TEXT("ControlTest"));
  if(inject){
   static int passed=0;
   auto testInput=[&](const TCHAR* kind,bool ok){
    UE_LOG(LogTemp,Display,TEXT("INPUT_TEST %s %s"),kind,ok?TEXT("ok"):TEXT("fail"));passed+=int(ok);
   };
   auto key=[&](FKey k,EInputEvent e=IE_Pressed){
    auto gv=World->GetGameViewport();
    FInputKeyEventArgs a;
    a.Key=k;a.Event=e;a.Viewport=gv->Viewport;
    gv->InputKey(a);
   };
   if(Frame==3){
    testInput(TEXT("cursor"),PC->bShowMouseCursor && World->GetGameViewport()->GetMouseLockMode()==EMouseLockMode::DoNotLock);
    Mouse=FVector2D(Width*.5,Height*.5);key(EKeys::LeftMouseButton);
   }
   if(Frame==4)Mouse+=FVector2D(77,48);
   if(Frame==5){
    key(EKeys::LeftMouseButton,IE_Released);
    testInput(TEXT("right-drag"),Shot==0&&Yaw>8 && Pitch>51 && !Left);
    key(EKeys::RightMouseButton);
   }
   if(Frame==6)Mouse+=FVector2D(23,31);
   if(Frame==7){
    key(EKeys::RightMouseButton,IE_Released);
    testInput(TEXT("pan"),Shot==0&&V::Dist(Goal,W(332,0,231))>1&&!Right);key(EKeys::Home);
   }
   if(Frame==8){
    Mouse=FVector2D(Width*.53,Height*.52);
    key(EKeys::MouseScrollUp);
    testInput(TEXT("zoom-in"),Range<600&&V::Dist(Goal,W(332,0,231))>1);
    key(EKeys::MouseScrollDown);
    testInput(TEXT("zoom-out"),Range>690);
    key(EKeys::Home);
   }
   if(Frame==10){
    key(EKeys::F);
    testInput(TEXT("focus"),Range<=75);
    key(EKeys::H);testInput(TEXT("hud"),Hidden);key(EKeys::H);
    key(EKeys::Three);testInput(TEXT("size"),Size==2);key(EKeys::Two);
    key(EKeys::Home);
   }
   if(Frame==11)key(EKeys::LeftMouseButton);
   if(Frame==12)Mouse.X-=81.;
   if(Frame==13){
    key(EKeys::LeftMouseButton,IE_Released);
    testInput(TEXT("left-drag"),Yaw< -25.&&Shot==0&&!Left);
    key(EKeys::Home);Mouse=FVector2D(Width*.53,Height*.52);
    key(EKeys::Tab);testInput(TEXT("wide-mode"),Mode==1);
    key(EKeys::Tab);testInput(TEXT("giant-mode"),Mode==3&&Wide);
    key(EKeys::Tab);testInput(TEXT("sweep-mode"),Mode==2);
    key(EKeys::Q);key(EKeys::Q);key(EKeys::Q);testInput(TEXT("reverse-switch"),Mode==0);
    key(EKeys::B);testInput(TEXT("quick-sweep"),Infinite&&Wave.Num()==54);
    key(EKeys::B);testInput(TEXT("cancel"),Wave.IsEmpty());
   }
   if(Frame==15||Frame==41){
    key(EKeys::LeftMouseButton);Mouse+=FVector2D(1,1);key(EKeys::LeftMouseButton,IE_Released);
    testInput(Frame==15?TEXT("click"):TEXT("repeat"),Shot==(Frame==15?1:2));
   }
   if(Frame==67){
    testInput(TEXT("fracture"),Hits==2&&VisualCount()>0);
    key(EKeys::R);testInput(TEXT("reset"),Hits==0&&VisualCount()==0&&Pending.Num()==0);
    UE_LOG(LogTemp,Display,TEXT("INPUT_TESTS_FINISHED %d / 19"),passed);
    FPlatformMisc::RequestExit(false);return;
   }
  }else
#endif
  if(PC->GetMousePosition(x,y)){
   if((Mouse-FVector2D(x,y)).SizeSquared()>2.)WakeInput();
   Mouse=FVector2D(x,y);
  }
  if(Left||Right){
   if((Mouse-Down).SizeSquared()>28.)Dragged=true;
   FVector2D delta=Mouse-Prev;
   if(Dragged&&!delta.IsNearlyZero()){
    if(Left){
     Yaw=FMath::Fmod(Yaw+delta.X*(Opt.Invert?-.233:.233),360.);
     Pitch=FMath::Clamp(Pitch+delta.Y*.194,1.2,89.7);
    }else{
     V move=Cam->GetActorRightVector()*(-delta.X)+Cam->GetActorUpVector()*delta.Y;
     Goal+=move*(Distance*111./FMath::Max(Width,1));Goal.Z=FMath::Clamp(Goal.Z,0.,5200.);
    }
   }
   Prev=Mouse;
  }
  const double fwd=(PC->IsInputKeyDown(EKeys::W)?1.:0.)-(PC->IsInputKeyDown(EKeys::S)?1.:0.);
  const double side=(PC->IsInputKeyDown(EKeys::D)?1.:0.)-(PC->IsInputKeyDown(EKeys::A)?1.:0.);
  Goal+=FRotator(0,Yaw,0).RotateVector(V(fwd,side,0))*Distance*(dt*55.);
 }
 if(Series||DualFilm){Director();}else if(Timed){Bench();}else if(MovementTest){MovementTrial();}else if(WalkTest){WalkTrial();}else if(Verify){Audit();}else if(Reel){
  double u=sat((Frame-32.)/419.);
  Goal=Look=W(388.+2.*u,12.-2.65*u,273.);
  Yaw=16.-25.*u;
  Pitch=8.+14.*smooth(u);
  Range=Distance=55.-10.*sin(u*PI)+5.*u;
  if(Frame==60||Frame==172){
   Mouse=FVector2D(Width*(Frame==60?.390:.591),Height*(Frame==60?.42:.54));
   Size=Frame==60?1:2;
   Key(EKeys::LeftMouseButton,IE_Pressed);Key(EKeys::LeftMouseButton,IE_Released);
  }
  if(Frame>=452){UE_LOG(LogTemp,Display,TEXT("REEL_COMPLETE"));FPlatformMisc::RequestExit(false);return;}
 }else if(Demo){
  if(Frame==11){
   int n=0;
   for(int tag=1;tag<=25;tag++){
    // Pick a real face from each original batch family, never a preset point.
    auto tile=Tiles.FindByPredicate([&](const FTile& m){return m.Tag==tag&&m.Data.Ind.Num()>0;});
    if(!tile)continue;
    auto& d=tile->Data;int best=-1;double area=0;
    for(int i=0;i<d.Ind.Num();i+=3){
     V p=d.Pt[d.Ind[i]],q=d.Pt[d.Ind[i+1]],s=d.Pt[d.Ind[i+2]];double a=(q-p).Cross(s-p).SizeSquared();
     if(a>area){area=a;best=i;}
    }
    if(best<0)continue;
    V p=d.Pt[d.Ind[best]],q=d.Pt[d.Ind[best+1]],s=d.Pt[d.Ind[best+2]];
    V normal=(q-p).Cross(s-p).GetSafeNormal(),centre=(p+q+s)/3.;
    FTarget pick;
    if(Ray(centre+normal*.092,-normal,pick)){
     pick.Radius=149;Carve(pick);n+=(Hits==1 && pick.Tag==tag)?1:0;
    }
    Reset();
   }
   UE_LOG(LogTemp,Display,TEXT("FAMILY_TEST success=%d / 25"),n);
  }
  if(Frame==18){Goal=Look=W(393,11,273);Pitch=14.;Yaw=11.;Range=Distance=59;}
  if(Frame==140){Goal=Look=W(188,15,113);Pitch=53.;Yaw=-21.;Range=Distance=82;}
  if(Frame==231){Goal=Look=W(516,12,151);Pitch=27.;Yaw=8.;Range=Distance=80;}
  if(Frame==34||Frame==94||Frame==162||Frame==250){
   Mouse=FVector2D(Width*(Frame==94?.79:.505),Height*.5);
   Key(EKeys::LeftMouseButton,IE_Pressed);Key(EKeys::LeftMouseButton,IE_Released);
  }
  if(Frame==344){Reset();Home();}
  if(Frame>=361){UE_LOG(LogTemp,Display,TEXT("WALK_COMPLETE"));FPlatformMisc::RequestExit(false);return;}
 }
 Camera(dt);UpdateFoliage();
 if(ShotID==15)OtherAngle(Frame-48+Offset);
 for(auto& e:Bursts){
  double t=Time-e.Start;
  if(!e.Cut&&e.Spot.BodyID>0){
   if(auto* obj=Debris.Find(e.Spot.BodyID)){
    FTransform pose=obj->Body->GetComponentTransform();
    e.Spot.Pos=pose.TransformPosition(e.Anchor);
    e.Spot.Normal=pose.TransformVectorNoScale(e.AxisLocal);
   }else if(!Stock.Contains(e.Spot.BodyID))e.Spot.BodyID=-1;
  }
  if(t>=0&&!e.Cut&&e.Start>0){e.Cut=true;
   if(Series||DualFilm){
    const V to=e.Spot.Pos-Eye;
    const double pan=FMath::Clamp(to.Dot(Cam->GetActorRightVector())/
      FMath::Max(1.,to.Dot(Cam->GetActorForwardVector())*tan(Fov*PI/360.)),-1.,1.);
    UE_LOG(LogTemp,Display,TEXT("SOUND_EVENT frame=%d wide=%d radius=%.1f pan=%.4f dist=%.1f"),Frame-48,int(e.Spot.Wide),e.Spot.Radius,pan,to.Size()*.01);
   }
   if(e.Auto)StormDone++;
   if(e.Spot.Crown)Spectacle(e.Spot);
   Carve(e.Spot);
  }
  if(t<6.)Fx(e,t);
  if(t>5.08&&e.Player.IsValid())e.StopSound();
 }
 TrimAudio(false);RetireCinders(false);WaveStep();UpdateStorm();
 Sim();
 for(int i=Chips.Num()-1;i>=0;i--){
  auto& b=Chips[i];
  if(Time-b.Spawn>(Series?8.5:5.65)||i<Chips.Num()-MaxSparks){
   b.Model->DestroyComponent();b.Body->DestroyComponent();Chips.RemoveAtSwap(i);
  }else if((Time-b.Spawn>4.1||(!Series&&Time-b.Spawn>1.12&&b.Body->GetComponentLocation().Z<115.&&
      b.Body->IsSimulatingPhysics()&&b.Body->GetPhysicsLinearVelocity().SizeSquared()<16.*16.))&&b.Body->IsSimulatingPhysics()){
   b.Body->SetSimulatePhysics(false);b.Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  }
 }
 if(BRecording)SyncDust();
 SpikeMs=(FPlatformTime::Seconds()-frameStart)*1000.;
}


void FTableau::Write(FViewport* view){
 if(!Ready||!Demo||Timed)return;
 int n=Frame;
 if(Series||DualFilm){n=n-48+Offset;if(n<Offset||n>=MaxFrames+Offset)return;
  if(DualFilm&&FParse::Param(FCommandLine::Get(),TEXT("WalkSegment"))&&(n<261||n>=612))return;
  if(Snap && n%24!=0&&n!=MaxFrames-1+Offset)return;
 }else if(MovementTest){
  if(n%30!=0&&n!=25&&n!=81&&n!=116&&n!=555&&n!=648&&n!=759&&n!=1085)return;
 }else if(WalkTest){
  if(n!=13&&n!=65&&n!=128&&n!=168&&n!=189&&n!=265&&n!=365&&n!=423&&n!=477&&n!=511&&n!=566&&n!=615&&n!=705&&n!=805&&n!=890&&n!=947&&n!=1005&&n!=1020&&n!=1060&&n!=1110)return;
 }else if(Verify&&FParse::Param(FCommandLine::Get(),TEXT("GrainPass"))){if(n!=17&&n!=27&&n!=47&&n!=78&&n!=93&&n!=102&&n!=113&&n!=124&&n!=136&&n!=221&&n!=249&&n!=268&&n!=290&&n!=323&&n!=370&&n!=383)return;
 }else if(Verify&&FParse::Param(FCommandLine::Get(),TEXT("Stress"))){if(n%900&&n!=103&&n!=192&&n!=427)return;
 }else if(Verify&&FParse::Param(FCommandLine::Get(),TEXT("BasinTest"))){
  if(n!=18&&n!=45&&n!=72&&n!=108&&n!=171&&n!=278&&n!=448&&n!=677&&n!=780&&n!=856&&n!=1050&&n!=1335&&n!=1440&&n!=1660&&n!=2020&&n!=2200)return;
 }else if(Verify){if(n!=1090&&n!=1890&&n!=2070&&n!=2256&&n!=18&&n!=60&&n!=140&&n!=202&&n!=288&&n!=415&&n!=605&&n!=643&&n!=728&&n!=840&&n!=965&&n!=1155&&n!=1390&&n!=1515&&n!=1680)return;}
 else if(Reel){n-=32;if(n<0||n>=420)return;}
 else if(n!=10&&n!=32&&n!=54&&n!=67&&n!=93&&n!=134&&n!=156&&n!=194&&n!=226&&n!=275&&n!=340&&n!=359)return;
 FIntPoint res=view->GetSizeXY();
 TArray<FColor> pix;
 if(!view->ReadPixels(pix)||pix.Num()!=res.X*res.Y){UE_LOG(LogTemp,Error,TEXT("READ FAILED"));return;}
 if(ShotID==15)CompositeAngles(n,pix,res);
 auto& enc=FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
 auto jpg=enc.CreateImageWrapper(EImageFormat::JPEG);
 if(jpg->SetRaw(pix.GetData(),int64(pix.Num())*4,res.X,res.Y,ERGBFormat::BGRA,8)){
  auto data=jpg->GetCompressed(97);
  FString file=Folder/FString::Printf(TEXT("%05d.jpg"),n);
  if(!FFileHelper::SaveArrayToFile(data,*file))UE_LOG(LogTemp,Error,TEXT("SAVE FAILED"));
 }

}
ADiorama::ADiorama(){
 PrimaryActorTick.bTickEvenWhenPaused=true;PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.bStartWithTickEnabled=true;PrimaryActorTick.TickGroup=TG_PrePhysics;
 DefaultPawnClass=nullptr;HUDClass=ATableauHUD::StaticClass();
}
void ADiorama::BeginPlay(){Super::BeginPlay();Set=new FTableau;Set->Init(GetWorld());SetActorTickEnabled(true);}
void ADiorama::Tick(float dt){Super::Tick(dt);if(Set)Set->Run(dt);}
void ADiorama::EndPlay(const EEndPlayReason::Type r){delete Set;Set=nullptr;Super::EndPlay(r);}
void UFilmViewport::Draw(FViewport* vp,FCanvas* canv){
 Super::Draw(vp,canv);
 auto gm=GetWorld()?Cast<ADiorama>(GetWorld()->GetAuthGameMode()):nullptr;
 if(gm&&gm->Set)gm->Set->Write(vp);
}

bool UFilmViewport::InputAxis(const FInputKeyEventArgs& e){
 auto* game=GetWorld()?Cast<ADiorama>(GetWorld()->GetAuthGameMode()):nullptr;
 if(game&&game->Set&&!game->Set->Demo&&game->Set->MouseLook()&&!game->Set->Menu){
  if(e.Key==EKeys::MouseX){game->Set->TurnHead(e.AmountDepressed,0.);return true;}
  if(e.Key==EKeys::MouseY){game->Set->TurnHead(0.,e.AmountDepressed);return true;}
 }
 return Super::InputAxis(e);
}
void UFilmViewport::LostFocus(FViewport* viewport){
 auto* game=GetWorld()?Cast<ADiorama>(GetWorld()->GetAuthGameMode()):nullptr;
 if(game&&game->Set&&game->Set->Playing)game->Set->ViewFocus(false);
 Super::LostFocus(viewport);
}
void UFilmViewport::ReceivedFocus(FViewport* viewport){
 Super::ReceivedFocus(viewport);
 auto* game=GetWorld()?Cast<ADiorama>(GetWorld()->GetAuthGameMode()):nullptr;
 if(game&&game->Set&&game->Set->Playing)game->Set->ViewFocus(true);
}
bool UFilmViewport::InputKey(const FInputKeyEventArgs& e){
 auto gm=GetWorld()?Cast<ADiorama>(GetWorld()->GetAuthGameMode()):nullptr;
 if(gm&&gm->Set&&!gm->Set->Demo&&gm->Set->Ready){
  auto s=gm->Set;float x,y;
  if(!s->WalkFocus&&e.Event!=IE_Released)return Super::InputKey(e);
#if WITH_EDITOR
  if(!FParse::Param(FCommandLine::Get(),TEXT("ControlTest")))
#endif
  if((s->Menu||!s->MouseLook())&&s->PC->GetMousePosition(x,y))s->Mouse=FVector2D(x,y);
  const bool menu=s->Menu;
  if(s->Menu&&(e.Key==EKeys::MouseX||e.Key==EKeys::MouseY))s->Navigating=0;
  s->Key(e.Key,e.Event);
  if((menu||s->Menu||e.Key==EKeys::F3||e.Key==EKeys::Escape)&&e.Event!=IE_Released)return true;
  if(e.Key==EKeys::Tab||e.Key==EKeys::Q||e.Key==EKeys::V||e.Key==EKeys::G)return true;
 }
 return Super::InputKey(e);
}
void ATableauHUD::DrawHUD(){
 Super::DrawHUD();auto g=Cast<ADiorama>(GetWorld()->GetAuthGameMode());
 if(!Canvas||!g||!g->Set||!g->Set->Ready)return;
 auto s=g->Set;int w=Canvas->SizeX,h=Canvas->SizeY;
 if(s->Menu||s->Hidden){s->DrawUI(this,w,h);return;}
 if(s->MouseLook()){s->DrawUI(this,w,h);s->WalkHUD(this,w,h);return;}
 if((s->Series||!s->UIReady)&&s->Overlay.Num()==24){
  int k=20;while(k>0&&(s->Overlay[k]->GetSizeX()>w*.962||s->Overlay[k]->GetSizeY()>h*.089))k-=4;
  auto bar=s->Overlay[k],mark=s->Overlay[k+1+FMath::Min(2,s->Mode)];int m=FMath::Max(14,h/42);
  int bw=FMath::Min(int(w*.976),bar->GetSizeX()),bh=FMath::RoundToInt(bar->GetSizeY()*double(bw)/bar->GetSizeX());
  int mw=FMath::Min(int(w*.91),mark->GetSizeX()),mh=FMath::RoundToInt(mark->GetSizeY()*double(mw)/mark->GetSizeX());
  s->ModeRect=FVector2D(m+mw,m+mh);
  DrawTexture(bar,(w-bw)/2,h-bh-m,bw,bh,0,0,1,1);
  if(s->Series||!s->UIReady){
  DrawTexture(mark,m,m,mw,mh,0,0,1,1);
  C accent=s->Mode==2?C(1,.28f,.21f):s->Wide?C(1,.49f,.2f):C(.37f,.92f,.8f);
  if(s->Infinite){
   DrawRect(C(.064f,.07f,.086f,.9f),m,m+mh+5,mw,6);
   DrawRect(C(1,.23f,.1f),m,m+mh+5,mw*s->Steps/double(FMath::Max(1,s->Cells)),6);
  }
  DrawRect(accent,m+mw*(.659+.063*s->Size),m+mh*.78,mw*.031,FMath::Max(2,mh/27));
  }
 }

 s->DrawUI(this,w,h);
 if(!s->Series)s->Guide(this,w,h);
 if(s->Mouse.X>0&&!s->Buttons.ContainsByPredicate([&](const FMenuRect& r){return r.Hit(s->Mouse);})&&s->Mouse.Y>0&&(!s->Dragged||(!s->Right&&!s->Left))){
  double x=s->Mouse.X,y=s->Mouse.Y;
  double radius=(s->Mode==3?20+s->Size*3:s->Wide?15+s->Size*2:9+s->Size*2)*FMath::Max(.84,h/1130.);
  for(int i=0;i<20;i++){
   double a=2*PI*i/20.,b=2*PI*(i+1)/20.;
   DrawLine(x+radius*cos(a),y+radius*sin(a),x+radius*cos(b),y+radius*sin(b),C(.02f,.02f,.02f,.48f),3);
   DrawLine(x+radius*cos(a),y+radius*sin(a),x+radius*cos(b),y+radius*sin(b),s->Mode==3?C(1,.25,.12f):s->Mode==2?C(1,.18f,.105f):s->Wide?C(1,.41f,.13f):C(.39f,1,.81f),1.65f);
  }
 }
}
