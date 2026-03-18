#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Components/SkeletalMeshComponent.h"
// #include "ClothingSystemRuntimeInterface.h"
// #include "ChaosCloth/ChaosClothingSimulationInteractor.h"
// #include "ClothingAssetBase.h"

#include "UChaosClothRTPCsStateSubsystem.generated.h"

UCLASS()
class CHAOSCLOTHRTPCFUNCTIONS_API UChaosClothRTPCsStateSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    // Cloth sim data
    const TMap<int32, FClothSimulData>& GetPreviousClothSimData(USkeletalMeshComponent* InSkeletalMeshComponent);
    void SetPreviousClothSimData(USkeletalMeshComponent* InSkeletalMeshComponent, const TMap<int32, FClothSimulData>& InCurrentSimData);

    // Cloth actor transforms
    const FTransform GetPreviousClothMeshTransform(USkeletalMeshComponent* InSkeletalMeshComponent);
    void SetPreviousClothMeshTransform(USkeletalMeshComponent* InSkeletalMeshComponent, const FTransform InCurrentTransform);

    // Contacting mesh's transforms
    const FTransform GetPreviousContactingMeshTransform(UMeshComponent* InMeshComponent);
    void SetPreviousContactingMeshTransform(UMeshComponent* InMeshComponent, const FTransform InCurrentTransform);

protected:
    TMap<TWeakObjectPtr<USkeletalMeshComponent>, TMap<int32, FClothSimulData>> PrevClothSimulDataStore;
    const TMap<int32, FClothSimulData> EmptyClothSimulData;

    const FTransform EmptyTransform;

    TMap<TWeakObjectPtr<USkeletalMeshComponent>, FTransform> PrevSkeletalMeshTransformStore;

    TMap<TWeakObjectPtr<UMeshComponent>, FTransform> PrevContactingMeshTransformStore;
};