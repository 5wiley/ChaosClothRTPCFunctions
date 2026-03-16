

#include "UChaosClothRTPCsStateSubsystem.h"
#include "Engine/World.h"

void UChaosClothRTPCsStateSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{}

void UChaosClothRTPCsStateSubsystem::Deinitialize()
{}

const TMap<int32, FClothSimulData>& UChaosClothRTPCsStateSubsystem::GetPreviousClothSimData(
    USkeletalMeshComponent* InSkeletalMeshComponent
) {
    if(InSkeletalMeshComponent)
    {
        const TMap<int32, FClothSimulData>* PrevData = PreviousDataStore.Find(InSkeletalMeshComponent);
        if (PrevData)
        {
            return *PrevData;
        }
        else
        {
            return EmptySimulDataMap;
        }
    }
    else
    {
        return EmptySimulDataMap;
    }
}

void UChaosClothRTPCsStateSubsystem::SetPreviousClothSimData(
    USkeletalMeshComponent* InSkeletalMeshComponent, const TMap<int32, FClothSimulData>& InCurrentSimData
) {
    if(!InSkeletalMeshComponent) return;

    PreviousDataStore.Add(InSkeletalMeshComponent, InCurrentSimData);
}