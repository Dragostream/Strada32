#include "Strada32.h"

#include "Buildables/FGBuildableFoundation.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "FGConstructDisqualifier.h"
#include "FGRecipeManager.h"
#include "FGSchematicManager.h"
#include "Materials/MaterialInstance.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, Strada32)

namespace
{
    constexpr double FoundationSize = 800.0;
    constexpr double MaxSnapDistance = 1800.0;
    constexpr double FreePlacementLift = 2.0;
    const FName DeckName(TEXT("Strada32Deck"));
}

AStrada32Segment::AStrada32Segment()
{
    Deck = CreateDefaultSubobject<UStaticMeshComponent>(DeckName);
    SetRootComponent(Deck);
    Deck->SetMobility(EComponentMobility::Movable);
    Deck->SetCollisionProfileName(TEXT("BlockAll"));
    Deck->SetGenerateOverlapEvents(false);
    PrimaryActorTick.bCanEverTick = false;
    mHologramClass = AStrada32Hologram::StaticClass();
    mSkipBuildEffect = true;
    mAllowColoring = false;
    mAllowPatterning = false;
    mShouldApplyCustomizationData = false;
    mIsConsideredForBaseWeightValue = 0.0f;
}

void AStrada32Segment::PostInitializeComponents()
{
    Deck->SetStaticMesh(RoadMesh);
    Super::PostInitializeComponents();
}

void AStrada32Segment::GetClearanceData_Implementation(TArray<FFGClearanceData>& Data) const
{
    Super::GetClearanceData_Implementation(Data);
    for (const FStrada32Clearance& Box : DeckClearance)
    {
        FFGClearanceData& Clearance = Data.AddDefaulted_GetRef();
        Clearance.ClearanceBox = FBox(-Box.HalfSize, Box.HalfSize);
        Clearance.RelativeTransform = FTransform(FRotator(0.0, Box.Yaw, 0.0), Box.Center);
    }
}

AStrada32Hologram::AStrada32Hologram()
{
    Preview = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Strada32Preview"));
    if (GetRootComponent())
    {
        Preview->SetupAttachment(GetRootComponent());
    }
    else
    {
        SetRootComponent(Preview);
    }
    Preview->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Preview->SetCastShadow(false);
    Preview->SetRenderCustomDepth(true);
    mSuppressBuildEffect = true;
    mMaxPlacementFloorAngle = 22.0f;
}

const AStrada32Segment* AStrada32Hologram::GetRoadDefaults() const
{
    const TSubclassOf<AActor> BuildClass = GetBuildClass();
    return BuildClass ? Cast<AStrada32Segment>(BuildClass->GetDefaultObject()) : nullptr;
}

void AStrada32Hologram::BeginPlay()
{
    if (const AStrada32Segment* Road = GetRoadDefaults())
    {
        Preview->SetStaticMesh(Road->GetRoadMesh());
        Road->GetClearanceData_Implementation(RoadClearance);
    }
    Super::BeginPlay();
    SetMaterialState(GetHologramMaterialState());
}

USceneComponent* AStrada32Hologram::SetupComponent(USceneComponent* Parent, UActorComponent* Template,
    const FName& Name, const FName& Socket)
{
    return Name == DeckName ? nullptr : Super::SetupComponent(Parent, Template, Name, Socket);
}

void AStrada32Hologram::SetMaterialState(EHologramMaterialState State)
{
    Super::SetMaterialState(State);
    Preview->SetCustomDepthStencilValue(GetStencilForHologramMaterialState(State));
    UMaterialInterface* Material = State == EHologramMaterialState::HMS_ERROR
        ? mInvalidPlacementMaterial.Get()
        : mValidPlacementMaterial.Get();
    if (Material)
    {
        for (int32 Slot = 0; Slot < Preview->GetNumMaterials(); ++Slot)
        {
            Preview->SetMaterial(Slot, Material);
        }
    }
}

bool AStrada32Hologram::IsValidHitResult(const FHitResult& Hit) const
{
    return (Hit.bBlockingHit && Hit.GetActor() && Hit.GetActor()->IsA<AStrada32Segment>())
        || Super::IsValidHitResult(Hit);
}

void AStrada32Hologram::ScrollRotate(int32 Delta, int32 Step)
{
    const AStrada32Segment* Road = GetRoadDefaults();
    if (mSnappedBuilding && Road && !Road->GetPorts().IsEmpty())
    {
        const int32 Count = Road->GetPorts().Num();
        SelectedPort = ((SelectedPort + Delta) % Count + Count) % Count;
        return;
    }
    Super::ScrollRotate(Delta, Step);
}

bool AStrada32Hologram::TrySnapToActor(const FHitResult& Hit)
{
    mSnappedBuilding = nullptr;
    const AStrada32Segment* Defaults = GetRoadDefaults();
    AStrada32Segment* Target = Cast<AStrada32Segment>(Hit.GetActor());
    if (!Target || !Defaults || Defaults->GetPorts().IsEmpty())
    {
        return false;
    }

    const FTransform* Closest = nullptr;
    double ClosestSquared = FMath::Square(MaxSnapDistance);
    for (const FTransform& Port : Target->GetPorts())
    {
        const FVector Location = Target->GetActorTransform().TransformPosition(Port.GetLocation());
        const double DistanceSquared = FVector::DistSquared(Hit.ImpactPoint, Location);
        if (DistanceSquared < ClosestSquared)
        {
            Closest = &Port;
            ClosestSquared = DistanceSquared;
        }
    }
    if (!Closest)
    {
        return false;
    }

    const TArray<FTransform>& Ports = Defaults->GetPorts();
    const FTransform& LocalPort = Ports[SelectedPort % Ports.Num()];
    const FTransform WorldPort = *Closest * Target->GetActorTransform();
    const double Yaw = WorldPort.Rotator().Yaw + 180.0 - LocalPort.Rotator().Yaw;
    const FRotator Rotation(0.0, Yaw, 0.0);
    const FVector Origin = WorldPort.GetLocation() - Rotation.RotateVector(LocalPort.GetLocation());
    SetActorLocationAndRotation(Origin, Rotation);
    mSnappedBuilding = Target;
    bAcceptableSurface = true;
    return true;
}

void AStrada32Hologram::SetHologramLocationAndRotation(const FHitResult& Hit)
{
    const AFGBuildableFoundation* Foundation = Cast<AFGBuildableFoundation>(Hit.GetActor());
    bAcceptableSurface = !Cast<AStrada32Segment>(Hit.GetActor()) && Hit.ImpactNormal.Z >= GetMinPlacementFloorZ();
    FVector Origin = Hit.ImpactPoint + FVector(0.0, 0.0, FreePlacementLift);
    double BaseYaw = 0.0;
    if (Foundation)
    {
        const FTransform FoundationTransform = Foundation->GetActorTransform();
        FVector Local = FoundationTransform.InverseTransformPosition(Hit.ImpactPoint);
        Local.X = FMath::GridSnap(Local.X - FoundationSize / 2.0, FoundationSize) + FoundationSize / 2.0;
        Local.Y = FMath::GridSnap(Local.Y - FoundationSize / 2.0, FoundationSize) + FoundationSize / 2.0;
        Origin = FoundationTransform.TransformPosition(Local) + FVector(0.0, 0.0, FreePlacementLift);
        BaseYaw = Foundation->GetActorRotation().Yaw;
    }
    SetActorLocationAndRotation(Origin, FRotator(0.0, ApplyScrollRotationTo(BaseYaw), 0.0));
}

void AStrada32Hologram::CheckValidFloor()
{
    if (!bAcceptableSurface)
    {
        AddConstructDisqualifier(UFGCDInvalidPlacement::StaticClass());
    }
}

void AStrada32Hologram::GetClearanceData(TArray<const FFGClearanceData*>& Data) const
{
    for (const FFGClearanceData& Clearance : RoadClearance)
    {
        Data.Add(&Clearance);
    }
}

UStrada32Schematic::UStrada32Schematic()
{
    mType = ESchematicType::EST_Milestone;
    mTechTier = 2;
    mTimeToComplete = 1.0f;
    RoadUnlock = CreateDefaultSubobject<UStrada32RecipeUnlock>(TEXT("RoadUnlock"));
    mUnlocks.Add(RoadUnlock);
}

void UStrada32Schematic::InitializeUnlock()
{
    RoadUnlock->SetRecipes(RoadRecipes);
}

UStrada32WorldModule::UStrada32WorldModule()
{
    bRootModule = true;
}

void UStrada32WorldModule::DispatchLifecycleEvent(ELifecyclePhase Phase)
{
    if (Phase == ELifecyclePhase::INITIALIZATION)
    {
        for (const TSubclassOf<UFGSchematic>& Schematic : mSchematics)
        {
            if (Schematic)
            {
                if (UStrada32Schematic* Roads = Cast<UStrada32Schematic>(Schematic->GetDefaultObject()))
                {
                    Roads->InitializeUnlock();
                }
            }
        }
    }
    Super::DispatchLifecycleEvent(Phase);
    if (Phase == ELifecyclePhase::POST_INITIALIZATION && GetWorld()->GetNetMode() != NM_Client)
    {
        AFGSchematicManager* Schematics = AFGSchematicManager::Get(GetWorld());
        AFGRecipeManager* Recipes = AFGRecipeManager::Get(GetWorld());
        if (Schematics && Recipes)
        {
            for (const TSubclassOf<UFGSchematic>& Schematic : mSchematics)
            {
                const UStrada32Schematic* Roads = Schematic
                    ? Cast<UStrada32Schematic>(Schematic->GetDefaultObject()) : nullptr;
                if (Roads)
                {
                    Recipes->RemoveAvailableRecipes(Roads->GetRetiredRecipes());
                    if (Schematics->IsSchematicPurchased(Schematic))
                    {
                        Recipes->AddAvailableRecipes(Roads->GetRoadRecipes());
                    }
                }
            }
        }
    }
}
