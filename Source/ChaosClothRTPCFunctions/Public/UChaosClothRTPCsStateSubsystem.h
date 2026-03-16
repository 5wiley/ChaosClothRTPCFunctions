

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

    const TMap<int32, FClothSimulData>& GetPreviousClothSimData(USkeletalMeshComponent* InSkeletalMeshComponent);
    void SetPreviousClothSimData(USkeletalMeshComponent* InSkeletalMeshComponent, const TMap<int32, FClothSimulData>& InCurrentSimData);

protected:
    TMap<TWeakObjectPtr<USkeletalMeshComponent>, TMap<int32, FClothSimulData>> PreviousDataStore;
    const TMap<int32, FClothSimulData> EmptySimulDataMap;
};