#include "Strada32Flexible.h"

#include "Components/SplineMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Buildables/FGBuildableFoundation.h"
#include "Engine/StaticMesh.h"
#include "FGConstructDisqualifier.h"
#include "FGTimeSubsystem.h"
#include "Net/UnrealNetwork.h"

namespace
{
    constexpr double DeckWidth = 3200.0;
    constexpr double SectionLength = 1600.0;
    constexpr double MinimumLength = 800.0;
    constexpr double MaximumLength = 50000.0;
    constexpr double MaximumGrade = 0.20;
    constexpr double MinimumRadius = 2400.0;
    constexpr double SnapRange = 1800.0;

    FVector ExitDirection(const FStrada32Route& Route)
    {
        return FRotator(0.0, Route.EndYaw, 0.0).Vector();
    }

    bool FindPort(const FHitResult& Hit, FTransform& Result)
    {
        const AStrada32Segment* Road = Cast<AStrada32Segment>(Hit.GetActor());
        if (!Road)
        {
            return false;
        }
        double Best = FMath::Square(SnapRange);
        bool bFound = false;
        for (const FTransform& Port : Road->GetPorts())
        {
            const FTransform WorldPort = Port * Road->GetActorTransform();
            const double Distance = FVector::DistSquared(WorldPort.GetLocation(), Hit.ImpactPoint);
            if (Distance < Best)
            {
                Result = WorldPort;
                Best = Distance;
                bFound = true;
            }
        }
        return bFound;
    }

    void UpdatePieces(AActor& Owner, UStaticMesh* Mesh, UMaterialInterface* Asphalt, const FStrada32Route& Route, bool bPreview,
        TArray<TObjectPtr<USplineMeshComponent>>& Pieces)
    {
        const int32 Count = Mesh && Route.IsValid() ? Route.GetPieceCount() : 0;
        while (Pieces.Num() > Count)
        {
            Pieces.Pop()->DestroyComponent();
        }

        for (int32 Index = 0; Index < Count; ++Index)
        {
            if (Index == Pieces.Num())
            {
                USplineMeshComponent* Piece = NewObject<USplineMeshComponent>(&Owner);
                Owner.AddInstanceComponent(Piece);
                Piece->SetupAttachment(Owner.GetRootComponent());
                Piece->SetMobility(EComponentMobility::Movable);
                Piece->SetForwardAxis(ESplineMeshAxis::X, false);
                Piece->SetGenerateOverlapEvents(false);
                Piece->SetCollisionProfileName(bPreview ? TEXT("NoCollision") : TEXT("BlockAll"));
                Piece->SetCastShadow(!bPreview);
                Piece->SetRenderCustomDepth(bPreview);
                Pieces.Add(Piece);
            }
            const double Start = double(Index) / Count;
            const double End = double(Index + 1) / Count;
            USplineMeshComponent* Piece = Pieces[Index];
            if (Piece->GetStaticMesh() != Mesh)
            {
                Piece->SetStaticMesh(Mesh);
                const int32 Slot = Mesh->GetMaterialIndex(TEXT("Asphalt"));
                if (Asphalt && Slot != INDEX_NONE)
                {
                    Piece->SetMaterial(Slot, Asphalt);
                }
            }
            Piece->SetStartAndEnd(Route.Position(Start), Route.Tangent(Start) / Count,
                Route.Position(End), Route.Tangent(End) / Count, false);
            if (Piece->IsRegistered())
            {
                Piece->UpdateMesh();
            }
            else
            {
                Piece->RegisterComponent();
            }
        }
    }

    void AddFurnitureMesh(AActor& Owner, UStaticMesh* Mesh, UMaterialInterface* Material, bool bPreview,
        FStrada32RoadFurniture& Furniture, int32& Index, const FTransform& Transform)
    {
        if (Index == Furniture.Meshes.Num())
        {
            UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(&Owner);
            Owner.AddInstanceComponent(Component);
            Component->SetupAttachment(Owner.GetRootComponent());
            Component->SetMobility(EComponentMobility::Movable);
            Component->SetStaticMesh(Mesh);
            if (Material)
            {
                Component->SetMaterial(0, Material);
            }
            Component->SetGenerateOverlapEvents(false);
            Component->SetCollisionProfileName(bPreview ? TEXT("NoCollision") : TEXT("BlockAll"));
            Component->SetRenderCustomDepth(bPreview);
            Furniture.Meshes.Add(Component);
        }
        UStaticMeshComponent* Component = Furniture.Meshes[Index++];
        Component->SetRelativeTransform(Transform);
        if (!Component->IsRegistered())
        {
            Component->RegisterComponent();
        }
    }

    void AddLampLight(AActor& Owner, FStrada32RoadFurniture& Furniture, int32& Index, const FVector& Position)
    {
        if (Owner.GetNetMode() == NM_DedicatedServer)
        {
            return;
        }
        if (Index == Furniture.Lights.Num())
        {
            UPointLightComponent* Light = NewObject<UPointLightComponent>(&Owner);
            Owner.AddInstanceComponent(Light);
            Light->SetupAttachment(Owner.GetRootComponent());
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetIntensity(9000.0f);
            Light->SetAttenuationRadius(2400.0f);
            Light->SetVisibility(false);
            Light->SetLightColor(FLinearColor(1.0, 0.88, 0.70));
            Light->SetCastShadows(false);
            Furniture.Lights.Add(Light);
        }
        UPointLightComponent* Light = Furniture.Lights[Index++];
        Light->SetRelativeLocation(Position);
        if (!Light->IsRegistered())
        {
            Light->RegisterComponent();
        }
    }
}

FVector FStrada32Route::Position(double Alpha) const
{
    const double Length = End.Size2D();
    return FMath::CubicInterp(FVector::ZeroVector, FVector(Length, 0.0, 0.0),
        End, ExitDirection(*this) * Length, Alpha);
}

FVector FStrada32Route::Tangent(double Alpha) const
{
    const double Length = End.Size2D();
    return FMath::CubicInterpDerivative(FVector::ZeroVector, FVector(Length, 0.0, 0.0),
        End, ExitDirection(*this) * Length, Alpha);
}

bool FStrada32Route::IsValid() const
{
    const double Length = End.Size2D();
    if (End.ContainsNaN() || !FMath::IsFinite(EndYaw) ||
        Length < MinimumLength || End.Size() > MaximumLength || End.X <= 0.0 || FMath::Abs(EndYaw) > 120.0)
    {
        return false;
    }

    const FVector StartDerivative(Length, 0.0, 0.0);
    const FVector EndDerivative = ExitDirection(*this) * Length;
    const FVector FirstAcceleration = 6.0 * End - 4.0 * StartDerivative - 2.0 * EndDerivative;
    const FVector LastAcceleration = -6.0 * End + 2.0 * StartDerivative + 4.0 * EndDerivative;
    for (int32 Sample = 0; Sample <= 24; ++Sample)
    {
        const double Alpha = Sample / 24.0;
        const FVector Velocity = Tangent(Alpha);
        const FVector Acceleration = FMath::Lerp(FirstAcceleration, LastAcceleration, Alpha);
        const double Speed = Velocity.Size2D();
        const double Cross = FMath::Abs(Velocity.X * Acceleration.Y - Velocity.Y * Acceleration.X);
        if (Speed < Length * 0.25 || FMath::Abs(Velocity.Z) > MaximumGrade * Speed ||
            Cross * MinimumRadius > Speed * Speed * Speed)
        {
            return false;
        }
    }
    return true;
}

int32 FStrada32Route::GetPieceCount() const
{
    double Length = 0.0;
    FVector Previous = FVector::ZeroVector;
    for (int32 Index = 1; Index <= 16; ++Index)
    {
        const FVector Point = Position(Index / 16.0);
        Length += FVector::Distance(Point, Previous);
        Previous = Point;
    }
    return FMath::Max(1, FMath::CeilToInt(Length / SectionLength));
}

void FStrada32Route::MakeClearance(TArray<FFGClearanceData>& Data) const
{
    const int32 Count = FMath::Max(2, GetPieceCount() * 4);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const FVector Start = Position(double(Index) / Count);
        const FVector Finish = Position(double(Index + 1) / Count);
        const FVector Delta = Finish - Start;
        const FVector Extent(FMath::Max(5.0, Delta.Size() * 0.5 - 12.0), DeckWidth * 0.5 - 15.0, 15.0);
        FFGClearanceData& Box = Data.AddDefaulted_GetRef();
        Box.ClearanceBox = FBox(-Extent, Extent);
        Box.RelativeTransform = FTransform(Delta.Rotation(), (Start + Finish) * 0.5 + FVector(0, 0, 18));
    }
}

AStrada32Flexible::AStrada32Flexible()
{
    mHologramClass = AStrada32FlexibleHologram::StaticClass();
    bReplicates = true;
}

void AStrada32Flexible::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AStrada32Flexible, Route);
}

void AStrada32Flexible::BeginPlay()
{
    Super::BeginPlay();
    if (bHasLamps && GetNetMode() != NM_DedicatedServer)
    {
        if (AFGTimeOfDaySubsystem* Time = AFGTimeOfDaySubsystem::Get(this))
        {
            Time->mOnDayStateDelegate.AddUniqueDynamic(this, &AStrada32Flexible::OnDayStateChanged);
        }
    }
    RebuildRoute();
}

void AStrada32Flexible::EndPlay(const EEndPlayReason::Type Reason)
{
    if (bHasLamps && GetNetMode() != NM_DedicatedServer)
    {
        if (AFGTimeOfDaySubsystem* Time = AFGTimeOfDaySubsystem::Get(this))
        {
            Time->mOnDayStateDelegate.RemoveDynamic(this, &AStrada32Flexible::OnDayStateChanged);
        }
    }
    Super::EndPlay(Reason);
}

void AStrada32Flexible::OnDayStateChanged(bool bIsDay)
{
    for (UPointLightComponent* Light : Furniture.Lights)
    {
        Light->SetVisibility(!bIsDay);
    }
}

void AStrada32Flexible::PostLoadGame_Implementation(int32 SaveVersion, int32 GameVersion)
{
    Super::PostLoadGame_Implementation(SaveVersion, GameVersion);
    RebuildRoute();
}

void AStrada32Flexible::SetRoute(const FStrada32Route& NewRoute)
{
    Route = NewRoute;
    RebuildRoute();
}

void AStrada32Flexible::RebuildRoute()
{
    RoutePorts.Reset();
    if (Route.IsValid())
    {
        RoutePorts.Emplace(FRotator(0, 180, 0), FVector::ZeroVector);
        RoutePorts.Emplace(FRotator(0, Route.EndYaw, 0), Route.End);
    }
    UpdatePieces(*this, GetSection(Route.ThicknessIndex), AsphaltOverride, Route, false, Pieces);
    UpdateFurniture(*this, Route, false, Furniture);
    if (!Furniture.Lights.IsEmpty())
    {
        if (const AFGTimeOfDaySubsystem* Time = AFGTimeOfDaySubsystem::Get(this))
        {
            OnDayStateChanged(!Time->IsNight());
        }
    }
}

UStaticMesh* AStrada32Flexible::GetSection(uint8 ThicknessIndex) const
{
    return ThicknessSections.IsValidIndex(ThicknessIndex) ? ThicknessSections[ThicknessIndex].Get() : SplineSection.Get();
}

void AStrada32Flexible::UpdateFurniture(AActor& TargetActor, const FStrada32Route& CurrentRoute, bool bPreview,
    FStrada32RoadFurniture& Objects) const
{
    int32 MeshIndex = 0;
    int32 LightIndex = 0;
    if (FurnitureMesh && (bHasLamps || bHasPiers) && CurrentRoute.IsValid())
    {
        constexpr int32 Samples = 128;
        double Distances[Samples + 1] = {};
        FVector Previous = FVector::ZeroVector;
        for (int32 Index = 1; Index <= Samples; ++Index)
        {
            const FVector Point = CurrentRoute.Position(double(Index) / Samples);
            Distances[Index] = Distances[Index - 1] + FVector::Distance(Point, Previous);
            Previous = Point;
        }
        const double Length = Distances[Samples];
        const double Spacing = bHasLamps ? 3200.0 : 4000.0;
        const int32 Count = FMath::Max(1, FMath::CeilToInt(Length / Spacing));
        int32 Upper = 1;
        for (int32 Index = 0; Index < Count; ++Index)
        {
            const double Target = Length * (Index + 0.5) / Count;
            while (Distances[Upper] < Target && Upper < Samples)
            {
                ++Upper;
            }
            const double Fraction = (Target - Distances[Upper - 1]) / (Distances[Upper] - Distances[Upper - 1]);
            const double Alpha = (Upper - 1 + Fraction) / Samples;
            const FVector Center = CurrentRoute.Position(Alpha);
            const FRotator Rotation(0, CurrentRoute.Tangent(Alpha).Rotation().Yaw, 0);
            const FVector Right = Rotation.RotateVector(FVector::RightVector);
            const auto Place = [&](const FVector& Position, const FVector& Scale)
            {
                AddFurnitureMesh(TargetActor, FurnitureMesh, FurnitureMaterial, bPreview, Objects, MeshIndex,
                    FTransform(Rotation, Position, Scale));
            };
            if (bHasLamps)
            {
                for (const double Side : {-1.0, 1.0})
                {
                    const FVector Foot = Center + Right * (Side * 1550.0);
                    Place(Foot + FVector(0, 0, 493), FVector(0.32, 0.32, 9.5));
                    const FVector Arm = Foot - Right * (Side * 125.0) + FVector(0, 0, 955);
                    Place(Arm, FVector(0.30, 2.8, 0.24));
                    const FVector Head = Arm - Right * (Side * 130.0);
                    Place(Head, FVector(0.95, 0.75, 0.30));
                    if (!bPreview)
                    {
                        AddLampLight(TargetActor, Objects, LightIndex, Head - FVector(0, 0, 20));
                    }
                }
            }
            else
            {
                const double DeckDepth = 100.0 * (1 << FMath::Min<int32>(CurrentRoute.ThicknessIndex, 2));
                const FVector Cap = Center - FVector(0, 0, DeckDepth + 35.0);
                Place(Cap, FVector(2.6, 18.0, 1.4));
                for (const double Side : {-1.0, 1.0})
                {
                    Place(Cap + Right * (Side * 600.0) - FVector(0, 0, 620), FVector(2.0, 2.0, 12.0));
                }
            }
        }
    }
    while (Objects.Meshes.Num() > MeshIndex)
    {
        Objects.Meshes.Pop()->DestroyComponent();
    }
    while (Objects.Lights.Num() > LightIndex)
    {
        Objects.Lights.Pop()->DestroyComponent();
    }
}

void AStrada32Flexible::GetClearanceData_Implementation(TArray<FFGClearanceData>& Data) const
{
    Super::GetClearanceData_Implementation(Data);
    if (Route.IsValid())
    {
        Route.MakeClearance(Data);
    }
}

AStrada32FlexibleHologram::AStrada32FlexibleHologram()
{
    if (!GetRootComponent())
    {
        SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("RouteRoot")));
    }
    mSuppressBuildEffect = true;
}

bool AStrada32FlexibleHologram::IsValidHitResult(const FHitResult& Hit) const
{
    const AStrada32Flexible* Defaults = GetFlexibleDefaults();
    const bool bFreeStart = Defaults && !Defaults->ThicknessSections.IsEmpty() && Hit.ImpactNormal.Z >= 0.7;
    return (Hit.bBlockingHit && (bStartLocked || bFreeStart || Cast<AStrada32Segment>(Hit.GetActor())))
        || Super::IsValidHitResult(Hit);
}

void AStrada32FlexibleHologram::OnInvalidHitResult()
{
    bValidStart = false;
    Route.End = FVector::ZeroVector;
    UpdatePreview();
    Super::OnInvalidHitResult();
}

bool AStrada32FlexibleHologram::TrySnapToActor(const FHitResult& Hit)
{
    FTransform Port;
    if (!FindPort(Hit, Port))
    {
        mSnappedBuilding = nullptr;
        return false;
    }
    mSnappedBuilding = Cast<AStrada32Segment>(Hit.GetActor());
    if (bStartLocked)
    {
        UpdateRoute(Port.GetLocation(), Port.Rotator().Yaw + 180.0);
    }
    else
    {
        SetActorLocationAndRotation(Port.GetLocation(), FRotator(0, Port.Rotator().Yaw, 0));
        bValidStart = true;
        UpdateRoute(GetActorLocation() + GetActorForwardVector() * SectionLength, GetActorRotation().Yaw);
    }
    return true;
}

void AStrada32FlexibleHologram::SetHologramLocationAndRotation(const FHitResult& Hit)
{
    if (!bStartLocked)
    {
        const AStrada32Flexible* Defaults = GetFlexibleDefaults();
        bValidStart = Defaults && !Defaults->ThicknessSections.IsEmpty() && Hit.ImpactNormal.Z >= 0.7;
        if (bValidStart)
        {
            const AFGBuildableFoundation* Foundation = Cast<AFGBuildableFoundation>(Hit.GetActor());
            const FVector Aim = Hit.TraceEnd - Hit.TraceStart;
            const double BaseYaw = Foundation ? Foundation->GetActorRotation().Yaw
                : FMath::GridSnap(Aim.Rotation().Yaw, 15.0);
            const double Yaw = FMath::UnwindDegrees(BaseYaw + FreeStartYaw);
            SetActorLocationAndRotation(Hit.ImpactPoint + FVector(0, 0, 2), FRotator(0, Yaw, 0));
            UpdateRoute(GetActorLocation() + GetActorForwardVector() * SectionLength, Yaw);
        }
        else
        {
            Route.End = FVector::ZeroVector;
            UpdatePreview();
        }
        return;
    }
    const FVector End = Hit.ImpactPoint + FVector(0, 0, 2.0);
    const double Heading = (End - GetActorLocation()).Rotation().Yaw;
    const double StartYaw = GetActorRotation().Yaw;
    UpdateRoute(End, StartYaw + 2.0 * FMath::FindDeltaAngleDegrees(StartYaw, Heading) + ExitYawOffset);
}

float AStrada32FlexibleHologram::GetBuildGunRangeOverride_Implementation() const
{
    return bStartLocked ? MaximumLength : Super::GetBuildGunRangeOverride_Implementation();
}

void AStrada32FlexibleHologram::ScrollRotate(int32 Delta, int32 Step)
{
    if (bStartLocked && !mSnappedBuilding)
    {
        ExitYawOffset = FMath::Clamp(ExitYawOffset + Delta * 5.0, -90.0, 90.0);
    }
    else if (!bStartLocked && !mSnappedBuilding)
    {
        FreeStartYaw = FMath::UnwindDegrees(FreeStartYaw + Delta * 15.0);
    }
}

bool AStrada32FlexibleHologram::DoMultiStepPlacement(bool IsRelease)
{
    if (IsRelease)
    {
        return false;
    }
    if (bStartLocked)
    {
        return Route.IsValid();
    }
    bStartLocked = bValidStart;
    return false;
}

bool AStrada32FlexibleHologram::HandleReset()
{
    if (!bStartLocked)
    {
        return Super::HandleReset();
    }
    bStartLocked = false;
    bValidStart = false;
    ExitYawOffset = 0.0;
    Route.End = FVector::ZeroVector;
    UpdatePreview();
    return true;
}

void AStrada32FlexibleHologram::SerializeConstructMessage(FArchive& Archive, FNetConstructionID Id)
{
    Super::SerializeConstructMessage(Archive, Id);
    Archive << Route.End << Route.EndYaw;
    const AStrada32Flexible* Defaults = GetFlexibleDefaults();
    if (Defaults && !Defaults->ThicknessSections.IsEmpty())
    {
        Archive << Route.ThicknessIndex;
        Route.ThicknessIndex = FMath::Min<uint8>(Route.ThicknessIndex, 2);
    }
    if (Archive.IsLoading())
    {
        bStartLocked = true;
        RouteClearance.Reset();
        if (Route.IsValid())
        {
            Route.MakeClearance(RouteClearance);
        }
    }
}

void AStrada32FlexibleHologram::CheckValidFloor()
{
    if (!Route.IsValid() || (!bStartLocked && !bValidStart))
    {
        AddConstructDisqualifier(UFGCDInvalidPlacement::StaticClass());
    }
}

void AStrada32FlexibleHologram::ConfigureActor(AFGBuildable* Building) const
{
    Super::ConfigureActor(Building);
    if (AStrada32Flexible* Road = Cast<AStrada32Flexible>(Building))
    {
        Road->SetRoute(Route);
    }
}

int32 AStrada32FlexibleHologram::GetBaseCostMultiplier() const
{
    const int32 Sections = Route.IsValid() ? Route.GetPieceCount() : 1;
    return Sections * (1 << FMath::Min<uint8>(Route.ThicknessIndex, 2));
}

const AStrada32Flexible* AStrada32FlexibleHologram::GetFlexibleDefaults() const
{
    const TSubclassOf<AActor> BuildClass = GetBuildClass();
    return BuildClass ? Cast<AStrada32Flexible>(BuildClass->GetDefaultObject()) : nullptr;
}

void AStrada32FlexibleHologram::GetSupportedBuildModes_Implementation(
    TArray<TSubclassOf<UFGBuildGunModeDescriptor>>& Modes) const
{
    const AStrada32Flexible* Defaults = GetFlexibleDefaults();
    if (!Defaults || Defaults->ThicknessModes.IsEmpty())
    {
        Super::GetSupportedBuildModes_Implementation(Modes);
        return;
    }
    for (const TSubclassOf<UFGHologramBuildModeDescriptor>& Mode : Defaults->ThicknessModes)
    {
        Modes.Add(Mode);
    }
}

void AStrada32FlexibleHologram::OnBuildModeChanged(TSubclassOf<UFGHologramBuildModeDescriptor> Mode)
{
    Super::OnBuildModeChanged(Mode);
    if (const AStrada32Flexible* Defaults = GetFlexibleDefaults())
    {
        const int32 Index = Defaults->ThicknessModes.IndexOfByKey(Mode);
        if (Index != INDEX_NONE && Route.ThicknessIndex != Index)
        {
            Route.ThicknessIndex = Index;
            UpdatePreview();
        }
    }
}

TSubclassOf<UFGHologramBuildModeDescriptor> AStrada32FlexibleHologram::SampleBuildGunMode(AFGBuildable* Building) const
{
    const AStrada32Flexible* Road = Cast<AStrada32Flexible>(Building);
    if (Road && Road->ThicknessModes.IsValidIndex(Road->Route.ThicknessIndex))
    {
        return Road->ThicknessModes[Road->Route.ThicknessIndex];
    }
    return Super::SampleBuildGunMode(Building);
}

void AStrada32FlexibleHologram::GetClearanceData(TArray<const FFGClearanceData*>& Data) const
{
    // At the first click only the attachment point is chosen.
    if (bStartLocked)
    {
        for (const FFGClearanceData& Box : RouteClearance)
        {
            Data.Add(&Box);
        }
    }
}

void AStrada32FlexibleHologram::SetMaterialState(EHologramMaterialState State)
{
    Super::SetMaterialState(State);
    for (USplineMeshComponent* Piece : Pieces)
    {
        Piece->SetCustomDepthStencilValue(GetStencilForHologramMaterialState(State));
    }
    for (UStaticMeshComponent* Component : Furniture.Meshes)
    {
        Component->SetCustomDepthStencilValue(GetStencilForHologramMaterialState(State));
    }
}

void AStrada32FlexibleHologram::UpdateRoute(const FVector& End, double WorldYaw)
{
    const FVector LocalEnd = GetActorTransform().InverseTransformPosition(End);
    const float LocalYaw = FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, WorldYaw);
    if (!Route.End.Equals(LocalEnd, 0.05) || !FMath::IsNearlyEqual(Route.EndYaw, LocalYaw, 0.01f))
    {
        Route.End = LocalEnd;
        Route.EndYaw = LocalYaw;
        UpdatePreview();
    }
}

void AStrada32FlexibleHologram::UpdatePreview()
{
    RouteClearance.Reset();
    if (Route.IsValid())
    {
        Route.MakeClearance(RouteClearance);
    }
    const AStrada32Flexible* Defaults = GetFlexibleDefaults();
    if (Defaults)
    {
        UpdatePieces(*this, Defaults->GetSection(Route.ThicknessIndex), Defaults->AsphaltOverride, Route, true, Pieces);
        Defaults->UpdateFurniture(*this, Route, true, Furniture);
    }
    SetMaterialState(GetHologramMaterialState());
}
