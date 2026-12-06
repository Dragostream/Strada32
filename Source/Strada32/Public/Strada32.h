#pragma once

#include "Buildables/FGBuildable.h"
#include "FGRecipe.h"
#include "FGSchematic.h"
#include "Hologram/FGBuildableHologram.h"
#include "Module/GameWorldModule.h"
#include "Resources/FGBuildingDescriptor.h"
#include "Unlocks/FGUnlockRecipe.h"
#include "Strada32.generated.h"

class UStaticMesh;
class UStaticMeshComponent;

USTRUCT(BlueprintType)
struct FStrada32Clearance
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Strada 32")
    FVector Center = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Strada 32")
    FVector HalfSize = FVector::OneVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Strada 32")
    float Yaw = 0.0f;
};

UCLASS(Blueprintable)
class STRADA32_API AStrada32Segment : public AFGBuildable
{
    GENERATED_BODY()

public:
    AStrada32Segment();
    virtual void PostInitializeComponents() override;
    virtual void GetClearanceData_Implementation(TArray<FFGClearanceData>& Data) const override;
    virtual bool ManagedByLightweightBuildableSubsystem() const override { return false; }

    UStaticMesh* GetRoadMesh() const { return RoadMesh; }
    virtual const TArray<FTransform>& GetPorts() const { return Ports; }

protected:
    UPROPERTY(EditDefaultsOnly, Category="Strada 32")
    TObjectPtr<UStaticMesh> RoadMesh;

    // Positions are on the driving surface. Each local X axis points out of the piece.
    UPROPERTY(EditDefaultsOnly, Category="Strada 32")
    TArray<FTransform> Ports;

    UPROPERTY(EditDefaultsOnly, Category="Strada 32")
    TArray<FStrada32Clearance> DeckClearance;

private:
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Deck;
};

UCLASS()
class STRADA32_API AStrada32Hologram : public AFGBuildableHologram
{
    GENERATED_BODY()

public:
    AStrada32Hologram();
    virtual void BeginPlay() override;
    virtual bool IsValidHitResult(const FHitResult& Hit) const override;
    virtual bool TrySnapToActor(const FHitResult& Hit) override;
    virtual void ScrollRotate(int32 Delta, int32 Step) override;
    virtual void SetHologramLocationAndRotation(const FHitResult& Hit) override;
    virtual void CheckValidFloor() override;
    virtual void GetClearanceData(TArray<const FFGClearanceData*>& Data) const override;
    virtual bool CanNudgeHologram() const override { return false; }

protected:
    virtual int32 GetRotationStep() const override { return 90; }
    virtual void SetMaterialState(EHologramMaterialState State) override;
    virtual USceneComponent* SetupComponent(USceneComponent* Parent, UActorComponent* Template,
        const FName& Name, const FName& Socket) override;

private:
    const AStrada32Segment* GetRoadDefaults() const;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Preview;

    TArray<FFGClearanceData> RoadClearance;
    int32 SelectedPort = 0;
    bool bAcceptableSurface = true;
};

UCLASS(Blueprintable)
class STRADA32_API UStrada32Descriptor : public UFGBuildingDescriptor
{
    GENERATED_BODY()
};

UCLASS(Blueprintable)
class STRADA32_API UStrada32Recipe : public UFGRecipe
{
    GENERATED_BODY()
};

UCLASS()
class STRADA32_API UStrada32RecipeUnlock : public UFGUnlockRecipe
{
    GENERATED_BODY()

public:
    void SetRecipes(const TArray<TSubclassOf<UFGRecipe>>& Recipes) { mRecipes = Recipes; }
};

UCLASS(Blueprintable)
class STRADA32_API UStrada32Schematic : public UFGSchematic
{
    GENERATED_BODY()

public:
    UStrada32Schematic();
    void InitializeUnlock();
    const TArray<TSubclassOf<UFGRecipe>>& GetRoadRecipes() const { return RoadRecipes; }
    const TArray<TSubclassOf<UFGRecipe>>& GetRetiredRecipes() const { return RetiredRecipes; }

protected:
    UPROPERTY(EditDefaultsOnly, Category="Strada 32")
    TArray<TSubclassOf<UFGRecipe>> RoadRecipes;

    UPROPERTY(EditDefaultsOnly, Category="Strada 32")
    TArray<TSubclassOf<UFGRecipe>> RetiredRecipes;

private:
    UPROPERTY(Instanced)
    TObjectPtr<UStrada32RecipeUnlock> RoadUnlock;
};

UCLASS(Abstract, Blueprintable)
class STRADA32_API UStrada32WorldModule : public UGameWorldModule
{
    GENERATED_BODY()

public:
    UStrada32WorldModule();
    virtual void DispatchLifecycleEvent(ELifecyclePhase Phase) override;
};
