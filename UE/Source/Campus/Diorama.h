#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Engine/GameViewportClient.h"
#include "ProceduralMeshComponent.h"
#include "Diorama.generated.h"

struct FCampusVertex{
 FVector3f Position,Normal;
 FVector2f UV;
 FColor Color;
};
UCLASS(Transient)
class CAMPUS_API UCampusView : public UProceduralMeshComponent {
 GENERATED_BODY()
public:
 TArray<FCampusVertex> Pixels;
 TArray<uint32> Faces;
 FBox SurfaceBox{ForceInit};
 void BeginSurface(int32 count,int32 indices);
 void EndSurface();
 virtual int32 GetNumMaterials()const override {return 1;}
 virtual FBoxSphereBounds CalcBounds(const FTransform& xf)const override;
 virtual FPrimitiveSceneProxy* CreateSceneProxy() override;
};

struct FTableau;
UCLASS()
class CAMPUS_API ADiorama : public AGameModeBase {
 GENERATED_BODY()
public:
 ADiorama();
 UFUNCTION()
 void OnImpact(UPrimitiveComponent* component,AActor* otherActor,UPrimitiveComponent* other,FVector impulse,const FHitResult& result);
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaSeconds) override;
 virtual void EndPlay(const EEndPlayReason::Type r) override;
 // FTableau is native C++ and is not scanned by the garbage collector.
 // Hold lazily used assets for this world's lifetime, including after reset.
 UPROPERTY(Transient)
 TArray<TObjectPtr<UObject>> SceneResources;
 FTableau* Set=nullptr;
};
UCLASS()
class CAMPUS_API UFilmViewport : public UGameViewportClient {
 GENERATED_BODY()
public:
 virtual bool InputKey(const FInputKeyEventArgs& e) override;
 virtual bool InputAxis(const FInputKeyEventArgs& e) override;
 virtual void LostFocus(FViewport* viewport) override;
 virtual void ReceivedFocus(FViewport* viewport) override;
 virtual void Draw(FViewport* InViewport,FCanvas* SceneCanvas) override;
};
UCLASS()
class CAMPUS_API ATableauHUD : public AHUD {
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};
