#pragma once

#include "Strada32.h"
#include "Strada32Flexible.generated.h"

class USplineMeshComponent;
class UPointLightComponent;
class UMaterialInterface;

USTRUCT()
struct FStrada32RoadFurniture
{
    GENERATED_BODY()

    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> Meshes;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UPointLightComponent>> Lights;
};

USTRUCT()
struct FStrada32Route
{
    GENERATED_BODY()

    UPROPERTY(SaveGame)
    FVector End = FVector::ZeroVector;

    UPROPERTY(SaveGame)
    float EndYaw = 0.0f;

    UPROPERTY(SaveGame)
    uint8 ThicknessIndex = 0;

    // Piloni: quota locale del terreno sotto ogni colonna (due per pilone, lato -1 poi +1),
    // misurata dall'ologramma al momento della posa. Vuoto nei tratti posati prima della 0.3.3,
    // che mantengono le colonne fisse da 12 m.
    UPROPERTY(SaveGame)
    TArray<float> PierGround;

    bool IsValid() const;
    int32 GetPieceCount() const;
    FVector Position(double Alpha) const;
    FVector Tangent(double Alpha) const;
    void MakeClearance(TArray<FFGClearanceData>& Data) const;
};

UCLASS(Blueprintable)
class STRADA32_API AStrada32Flexible : public AStrada32Segment
{
    GENERATED_BODY()

public:
    AStrada32Flexible();
    void SetRoute(const FStrada32Route& NewRoute);
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void PostLoadGame_Implementation(int32 SaveVersion, int32 GameVersion) override;
    virtual void PostSerializedFromBlueprint(bool isBlueprintWorld = false) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Props) const override;
    virtual const TArray<FTransform>& GetPorts() const override { return RoutePorts; }
    virtual void GetClearanceData_Implementation(TArray<FFGClearanceData>& Data) const override;

private:
    UFUNCTION()
    void RebuildRoute();

    UFUNCTION()
    void OnDayStateChanged(bool bIsDay);

    UPROPERTY(EditDefaultsOnly, Category="Strada 32")
    TObjectPtr<UStaticMesh> SplineSection;

    UPROPERTY(EditDefaultsOnly, Category="Strada 32")
    TArray<TObjectPtr<UStaticMesh>> ThicknessSections;

    UPROPERTY(EditDefaultsOnly, Category="Strada 32")
    TArray<TSubclassOf<UFGHologramBuildModeDescriptor>> ThicknessModes;

    UPROPERTY(EditDefaultsOnly, Category="Strada 32")
    TObjectPtr<UMaterialInterface> AsphaltOverride;

    UPROPERTY(EditDefaultsOnly, Category="Strada 32")
    TObjectPtr<UStaticMesh> FurnitureMesh;

    UPROPERTY(EditDefaultsOnly, Category="Strada 32")
    TObjectPtr<UMaterialInterface> FurnitureMaterial;

    // Lampione del gioco (StreetLight_static) per le varianti con lampioni; senza, i vecchi lampioni a cubi.
    UPROPERTY(EditDefaultsOnly, Category="Strada 32")
    TObjectPtr<UStaticMesh> LampMesh;

    UPROPERTY(EditDefaultsOnly, Category="Strada 32")
    bool bHasLamps = false;

    // Notte: luci accese e lampade dei lampioni del gioco illuminate (non salvato, segue l'ora del giorno).
    bool bLightsOn = false;

    UPROPERTY(EditDefaultsOnly, Category="Strada 32")
    bool bHasPiers = false;

    UStaticMesh* GetSection(uint8 ThicknessIndex) const;
    void UpdateFurniture(AActor& TargetActor, const FStrada32Route& CurrentRoute, bool bPreview,
        FStrada32RoadFurniture& Furniture) const;
    // Misura il terreno sotto le colonne partendo da Origin (l'ologramma o il tratto stesso, che viene escluso).
    void MeasurePierGround(const AActor& Origin, FStrada32Route& CurrentRoute) const;

    UPROPERTY(SaveGame, ReplicatedUsing=RebuildRoute)
    FStrada32Route Route;

    UPROPERTY(Transient)
    TArray<TObjectPtr<USplineMeshComponent>> Pieces;

    UPROPERTY(Transient)
    FStrada32RoadFurniture Furniture;

    TArray<FTransform> RoutePorts;

    friend class AStrada32FlexibleHologram;
};

UCLASS(Blueprintable)
class STRADA32_API AStrada32FlexibleHologram : public AFGBuildableHologram
{
    GENERATED_BODY()

public:
    AStrada32FlexibleHologram();
    virtual bool IsValidHitResult(const FHitResult& Hit) const override;
    virtual void OnInvalidHitResult() override;
    virtual bool TrySnapToActor(const FHitResult& Hit) override;
    virtual void SetHologramLocationAndRotation(const FHitResult& Hit) override;
    virtual void ScrollRotate(int32 Delta, int32 Step) override;
    virtual bool DoMultiStepPlacement(bool IsRelease) override;
    virtual bool HandleReset() override;
    virtual bool IsChanged() const override;
    virtual void SetupPendingConstructionHologram(AFGHologram* FromHologram) override;
    virtual bool CanNudgeHologram() const override { return false; }
    virtual float GetBuildGunRangeOverride_Implementation() const override;
    virtual void SerializeConstructMessage(FArchive& Archive, FNetConstructionID Id) override;
    virtual int32 GetBaseCostMultiplier() const override;
    virtual void GetSupportedBuildModes_Implementation(TArray<TSubclassOf<UFGBuildGunModeDescriptor>>& Modes) const override;
    virtual void OnBuildModeChanged(TSubclassOf<UFGHologramBuildModeDescriptor> Mode) override;
    virtual TSubclassOf<UFGHologramBuildModeDescriptor> SampleBuildGunMode(AFGBuildable* Building) const override;

protected:
    virtual void CheckValidFloor() override;
    virtual void ConfigureActor(AFGBuildable* Building) const override;
    virtual void GetClearanceData(TArray<const FFGClearanceData*>& Data) const override;
    virtual void SetMaterialState(EHologramMaterialState State) override;

private:
    void UpdateRoute(const FVector& End, double WorldYaw);
    void AimEnd(const FVector& End);
    double ExitYawFor(const FVector& End) const;
    bool IsRouteValidTo(const FVector& End) const;
    FVector ReachableEnd(const FVector& Ground) const;
    bool GetPlayerView(FVector& Origin, FRotator& Rotation) const;
    double RaiseHeightFromView(const FHitResult& Hit, const FVector& RaiseAnchor) const;
    void UpdateRaise(const FHitResult& Hit);
    void ResetPlacement();
    void UpdatePreview();
    void RefreshStartPreview();
    const AStrada32Flexible* GetFlexibleDefaults() const;

    UPROPERTY(Transient)
    TArray<TObjectPtr<USplineMeshComponent>> Pieces;

    UPROPERTY(Transient)
    FStrada32RoadFurniture Furniture;

    TArray<FFGClearanceData> RouteClearance;
    FStrada32Route Route;
    double ExitYawOffset = 0.0;
    bool bStartLocked = false;
    bool bValidStart = false;
    double FreeStartYaw = 0.0;
    FTransform LastPreviewTransform;

    // Passi con l'altezza: punti cliccati sul terreno, altezza sopra il punto del passo in corso (0-300 m)
    // e orientamento di base della partenza.
    bool bRaisingStart = false;
    bool bRaisingEnd = false;
    bool bStartWasFree = false;
    bool bHasEndGround = false;
    bool bPlacementDone = false;
    FVector StartGround = FVector::ZeroVector;
    FVector EndGround = FVector::ZeroVector;
    double RaiseHeight = 0.0;
    double RaiseBaseYaw = 0.0;

    // Tornando dal passo 3 al 2 l'altezza scelta resta ferma finché il giocatore non muove la vista.
    bool bRaiseFrozen = false;
    FVector RaiseFrozenOrigin = FVector::ZeroVector;
    FRotator RaiseFrozenView = FRotator::ZeroRotator;
};
