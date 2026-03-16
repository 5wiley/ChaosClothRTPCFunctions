// Copyright Epic Games, Inc. All Rights Reserved.

#include "ChaosClothRTPCFunctionsBPLibrary.h"
#include "UChaosClothRTPCsStateSubsystem.h"
#include "ChaosClothRTPCFunctions.h"

UChaosClothRTPCFunctionsBPLibrary::UChaosClothRTPCFunctionsBPLibrary(const FObjectInitializer& ObjectInitializer)
: Super(ObjectInitializer)
{

}

FClothRTPCsOutputPin UChaosClothRTPCFunctionsBPLibrary::ChaosClothRTPCFunctionsSampleFunction(float Param)
{
	FClothRTPCsOutputPin Output;
	FClothRTPCsState State;

	Output.ClothData.Empty();
	State.FrictionAmt = 0.0;
	State.FrictionAvg = 0.0;
	FName Name = FName("Test");

	Output.ClothData.Add(Name, State);
	return Output;
}

FClothRTPCsOutputPin UChaosClothRTPCFunctionsBPLibrary::CalculateFrictionInteraction(
		USkeletalMeshComponent* SimulatedSkeletalMesh,
		TArray<UMeshComponent*> ContactingMeshes
	)
{
	if (!SimulatedSkeletalMesh) return;

	UWorld* World = GEngine->GetWorldFromContextObject(SimulatedSkeletalMesh, EGetWorldErrorMode::ReturnNull);
	if (!World)
	{
		//return something // (something must always be returned)
	}

	UChaosClothRTPCsStateSubsystem* StateSubsystem = World-GetSubsystem<UChaosClothRTPCsStateSubsystem>();
	if (!StateSubsystem)
	{
		//return something // (something must always be returned)
	}


	FClothRTPCsOutputPin Output;
	Output.ClothData.Empty();

	const TMap<int32, FClothSimulData>& ClothSimulData = SimulatedSkeletalMesh->GetCurrentClothingData_AnyThread();

	// for cloth instances under actor
	for (const auto& Pair : ClothSimulData)
	{
		// Set current cloth data
		const int32 AssetID = Pair.Key;
		const FClothSimulData& SimData = Pair.Value;

		const TMap<int32, FClothSimulData>& PrevSimulData = StateSubsystem->GetPreviousClothSimData(SimulatedSkeletalMesh);
		FClothSimulData* PrevSimData = PrevClothSimulData.Find(AssetID);
		// There must be previous and current data for the data extraction to work
		if (!PrevSimData) return;

		ActorTransform = SkeletalMeshComponent->GetComponentTransform();

		// Prepare output struct
		FClothRTPCsState CurrentClothData;

		// First set asset name to Cloth_Asset_ID
		FName AssetName = FName(*FString::Printf(TEXT("Cloth_Asset_%d"), AssetID));
		// But if there is a name, use that instead
		if (SimulatedSkeletalMesh) if (UClothingAssetBase* ClothingAsset = SimulatedSkeletalMesh->GetMeshClothingAssets()[AssetID])
		{
			AssetName = ClothingAsset->GetFName();
		}
		CurrentClothData.ClothName = AssetName;

		// Iterate through vectors
		const TArray<FVector3f, TAlignedHeapAllocator<16>>& Positions = SimData.Positions;
		const TArray<FVector3f, TAlignedHeapAllocator<16>> PrevPositions = PrevSimData->Positions;

		double TotalParticleMovement = 0.0;
		int NumContactingVerticies = 0;

		for(constUMeshComponent& ConstactingMesh : ConstactingMeshes)
		{
			for (int32 i = 0; i < Positions.Num(); i++)
			{
				ParticleVector = FVector::ZeroVector;

				FVector WorldPos = ActorTransform.TransformPosition(FVector(Positions[i]));
				FVector PrevWorldPos = ActorTransform.TransformPosition(FVector(PrevPositions[i]));

				if (IsVertexTouching(WorldPos, ContactingMesh))
				{
					++NumContactingVerticies;
					ParticleVector = WorldPos - PrevWorldPos;
					const double ParticleMovement = ParticleVector.Size();
					TotalParticleMovement += ParticleMovement;

					// DrawDebugDirectionalArrow(
					// 			GetWorld(),           // The world context
					// 			WorldPos,        // Where the movement started
					// 			PrevWorldPos,          // Where the movement ended
					// 			10.0f,                // Size of the arrow head
					// 			FColor::Red,          // Color
					// 			false,                // Persistent (true = stays forever, false = one frame)
					// 			-1.f,                 // Lifetime (use -1 if drawing every tick)
					// 			SDPG_Foreground,                    // Depth priority
					// 			0.3f                  // Thickness of the line
					// );
				}
				// else
				// {
					// DrawDebugDirectionalArrow(
					// 			GetWorld(),           // The world context
					// 			WorldPos,        // Where the movement started
					// 			PrevWorldPos,          // Where the movement ended
					// 			10.0f,                // Size of the arrow head
					// 			FColor::Cyan,          // Color
					// 			false,                // Persistent (true = stays forever, false = one frame)
					// 			-1.f,                 // Lifetime (use -1 if drawing every tick)
					// 			SDPG_Foreground,                    // Depth priority
					// 			0.3f                  // Thickness of the line
					// );
				// }
			}
		}

		// Fill output struct
		CurrentClothData.FrictionAvg = ( TotalParticleMovement / NumContactingVerticies );
		CurrentClothData.FrictionAmt = NumContactingVerticies;

		OutputData.ClothData.Add(AssetName, CurrentClothData);

		// PrevActorTransform = ActorTransform;

		UE_LOG(LogTemp, Warning, TEXT("Name: %s"), *CurrentClothData.ClothName.ToString());
		UE_LOG(LogTemp, Warning, TEXT("Friction Amount: %f"), CurrentClothData.FrictionAmt);
		UE_LOG(LogTemp, Warning, TEXT("Friction Average: %f"), CurrentClothData.FrictionAvg);
	}

	StateSubsystem->SetPreviousClothSimulData(SimulatedSkeletalMesh, ClothSimulData);

	// TODO: previous actor transform and delta time in the state subsystem
}

bool UChaosClothRTPCFunctionsBPLibrary::IsVertexTouching(const FVector& VertexPos, UMeshComponent& ContactingMesh)
{
	float RadiusSqr = VertexTouchRadius * VertexTouchRadius;

	for (UMeshComponent* TargetMesh : NearbyMeshes)
	{
		// if the target mesh does not exist, go to the next loop
		if (!TargetMesh) continue;

		FClosestPointOnPhysicsAsset ClosestPointPhysics;
		FVector ClosestPointCollision;
		float DistanceSqr = -1.0;
		// This GetClosestPointOnPhysicsAsset requires... the respective point, ???, an whether or not to approximate


		if (USkeletalMeshComponent* SkelMesh = Cast<USkeletalMeshComponent>(TargetMesh))
		{
			// This returns a squared number because it uses the pythagorean therum to calculate the distance.
			// The true distance requires a square root, as per the equation. but square root is an expensive operation.
			DistanceSqr = SkelMesh->GetClosestPointOnPhysicsAsset(VertexPos, ClosestPointPhysics, true);
		}
		else if (UStaticMeshComponent* StaticMesh = Cast<UStaticMeshComponent>(TargetMesh))
		{
			DistanceSqr = StaticMesh->GetDistanceToCollision(VertexPos, ClosestPointCollision);
		}

		// less than 0 is an error. 0 is inside the mesh
		if (DistanceSqr >= 0.0f && DistanceSqr <= RadiusSqr)
		{
			return true;
		}
	}
	return false;
}