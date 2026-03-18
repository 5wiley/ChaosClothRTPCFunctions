#include "UChaosClothRTPCsStateSubsystem.h"
#include "Engine/World.h"

void UChaosClothRTPCsStateSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{}

void UChaosClothRTPCsStateSubsystem::Deinitialize()
{}

// Cloth sim data
const TMap<int32, FClothSimulData>& UChaosClothRTPCsStateSubsystem::GetPreviousClothSimData(
    USkeletalMeshComponent* InSkeletalMeshComponent
) {
    if(InSkeletalMeshComponent)
    {
        const TMap<int32, FClothSimulData>* PrevData = PrevClothSimulDataStore.Find(InSkeletalMeshComponent);
        if (PrevData) return *PrevData;

        return EmptyClothSimulData;
    }
    else
    {
        return EmptyClothSimulData;
    }
}

void UChaosClothRTPCsStateSubsystem::SetPreviousClothSimData(
    USkeletalMeshComponent* InSkeletalMeshComponent, const TMap<int32, FClothSimulData>& InCurrentSimData
) {
    if(!InSkeletalMeshComponent) return;

    PrevClothSimulDataStore.Add(InSkeletalMeshComponent, InCurrentSimData);
}


// Cloth actor transforms
const FTransform UChaosClothRTPCsStateSubsystem::GetPreviousClothMeshTransform(
    USkeletalMeshComponent* InSkeletalMeshComponent
) {
    if(InSkeletalMeshComponent)
    {
        const FTransform* PrevData = PrevSkeletalMeshTransformStore.Find(InSkeletalMeshComponent);
        if (PrevData) return *PrevData;

        return EmptyTransform;
    }
    return EmptyTransform;
}

void UChaosClothRTPCsStateSubsystem::SetPreviousClothMeshTransform(
    USkeletalMeshComponent* InSkeletalMeshComponent, const FTransform InCurrentTransform
) {
    if(!InSkeletalMeshComponent) return;

    PrevSkeletalMeshTransformStore.Add(InSkeletalMeshComponent, InCurrentTransform);
}


// Contacting mesh's transforms
const FTransform UChaosClothRTPCsStateSubsystem::GetPreviousContactingMeshTransform(
    UMeshComponent* InMeshComponent
) {
    if(InMeshComponent)
    {
        const FTransform* PrevData = PrevContactingMeshTransformStore.Find(InMeshComponent);
        if (PrevData) return *PrevData;

        return EmptyTransform;
    }
    return EmptyTransform;
}

void UChaosClothRTPCsStateSubsystem::SetPreviousContactingMeshTransform(
    UMeshComponent* InMeshComponent, const FTransform InCurrentTransform
) {
    if(!InMeshComponent) return;

    PrevContactingMeshTransformStore.Add(InMeshComponent, InCurrentTransform);
}