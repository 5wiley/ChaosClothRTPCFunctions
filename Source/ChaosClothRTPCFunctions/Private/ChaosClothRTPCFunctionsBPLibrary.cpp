// Copyright Epic Games, Inc. All Rights Reserved.

#include "ChaosClothRTPCFunctionsBPLibrary.h"
#include "UChaosClothRTPCsStateSubsystem.h"
#include "ChaosClothRTPCFunctions.h"
#include "DrawDebugHelpers.h"
// #include "ClothingSystemRuntimeInterface.h"

UChaosClothRTPCFunctionsBPLibrary::UChaosClothRTPCFunctionsBPLibrary(const FObjectInitializer& ObjectInitializer)
: Super(ObjectInitializer)
{

}

// This function is called by the blueprint's output pin
FClothRTPCsOutputPin UChaosClothRTPCFunctionsBPLibrary::ChaosClothCalculateFrictionRTPCs(
		float DeltaTime,
		USkeletalMeshComponent* SimulatedSkeletalMesh,
		TArray<UMeshComponent*> ContactingMeshes,
		const float VertexTouchRadius,
		bool bDrawDebug
	)
{
	FClothRTPCsOutputPin Output;
	Output.ClothData.Empty();

	UWorld* World = GEngine->GetWorldFromContextObject(SimulatedSkeletalMesh, EGetWorldErrorMode::ReturnNull);
	if (!World)
	{
		UE_LOG(LogTemp, Warning, TEXT("Could not find world from Skeletal Mesh"));
		return Output; // Output is empty here
	}

	UChaosClothRTPCsStateSubsystem* StateSubsystem = World->GetSubsystem<UChaosClothRTPCsStateSubsystem>();
	if (!StateSubsystem)
	{
		UE_LOG(LogTemp, Warning, TEXT("Could not create state subsystem"));
		return Output; // Output is empty here
	}

	float SquaredDeltaTime = DeltaTime * DeltaTime;

	const TMap<int32, FClothSimulData>& ClothSimulData = SimulatedSkeletalMesh->GetCurrentClothingData_AnyThread();
	const USkeletalMesh* SimulatedSkeletalMeshAsset = SimulatedSkeletalMesh->GetSkeletalMeshAsset();

	if (!&ClothSimulData)
	{
		UE_LOG(LogTemp, Warning, TEXT("Could not find current cloth sim data"));
		return Output;
	}

	const FTransform ActorTransform = SimulatedSkeletalMesh->GetComponentTransform();
	const FTransform PrevActorTransform = StateSubsystem->GetPreviousClothMeshTransform(SimulatedSkeletalMesh);
	const FVector ActorTransformVectorPerFrame = ActorTransform.GetLocation() - PrevActorTransform.GetLocation();
	// const FVector ActorSquaredDistancePerFrame = FVector::DistSquared(ActorTransform.GetLocation(), PrevActorTransform.GetLocation());
	// const double ActorVelocity = ActorSquaredDistancePerFrame / SquaredDeltaTime;

	double TotalParticleMovementSquared = 0.0;
	int NumContactingVerticies = 0;

	// for cloth instances under actor
	for (const auto& Pair : ClothSimulData)
	{
		// Set current cloth data
		const int32 AssetID = Pair.Key;
		const FClothSimulData& SimData = Pair.Value;

		const TMap<int32, FClothSimulData>& PrevSimulData = StateSubsystem->GetPreviousClothSimData(SimulatedSkeletalMesh);
		const FClothSimulData* PrevSimData = PrevSimulData.Find(AssetID);
		// There must be previous and current data for the data extraction to work
		if (!PrevSimData)
		{
			UE_LOG(LogTemp, Warning, TEXT("Could not find previos cloth sim data"));
			StateSubsystem->SetPreviousClothSimData(SimulatedSkeletalMesh, ClothSimulData);
			return Output;
		}

		// Prepare output struct
		FClothRTPCsState CurrentClothData;
		CurrentClothData.FrictionSpeed = 0.f;
		CurrentClothData.FrictionContact = 0.f;

		// First set asset name to Cloth_Asset_ID
		FName AssetName = FName(*FString::Printf(TEXT("Cloth_Asset_%d"), AssetID));
		// But if there is a name, use that instead
		if (SimulatedSkeletalMeshAsset)
		{
			const auto& ClothingAssets = SimulatedSkeletalMeshAsset->GetMeshClothingAssets();
			if (ClothingAssets.IsValidIndex(AssetID))
			{
				if (UClothingAssetBase* ClothingAsset = ClothingAssets[AssetID])
				{
					AssetName = ClothingAsset->GetFName();
				}
			}
		}
		CurrentClothData.ClothName = AssetName;

		// Iterate through vectors
		const TArray<FVector3f, TAlignedHeapAllocator<16>>& Positions = SimData.Positions;
		const TArray<FVector3f, TAlignedHeapAllocator<16>> PrevPositions = PrevSimData->Positions;

		if (ContactingMeshes.IsEmpty())
		{
			// Fill empty cloth data and move on to the next cloth object
			Output.ClothData.Add(CurrentClothData);
			continue;
			UE_LOG(LogTemp, Warning, TEXT("Contacting mesh array is empty, skipping"));
		}

		for(UMeshComponent* ContactingMesh : ContactingMeshes)
		{
			if (!ContactingMesh) continue;

			const FTransform ContactingMeshTransform = ContactingMesh->GetComponentTransform();
			const FTransform PrevContactingMeshTransform = StateSubsystem->GetPreviousContactingMeshTransform(ContactingMesh);
			const FVector ContactingMeshTransformVectorPerFrame = ContactingMeshTransform.GetLocation() - PrevContactingMeshTransform.GetLocation();

			const FVector RelativeVector = ActorTransformVectorPerFrame - ContactingMeshTransformVectorPerFrame;
			// float RelativeVelocity = RelativeVector.SizeSquared() / SquaredDeltaTime;

			for (int32 i = 0; i < Positions.Num(); i++)
			{
				FVector ParticleVector = FVector::ZeroVector;

				const FVector WorldPos = ActorTransform.TransformPosition(FVector(Positions[i]));
				const FVector PrevWorldPos = PrevActorTransform.TransformPosition(FVector(PrevPositions[i]));

				if (IsVertexTouching(WorldPos, ContactingMesh, VertexTouchRadius))
				{
					++NumContactingVerticies;
					ParticleVector = WorldPos - PrevWorldPos;
					const FVector RelativeParticleVector = ParticleVector - RelativeVector;
					if SquaredDeltaTime <= 0
					{
						const float ParticleMovementSquared = 0;
						UE_LOG(LogTemp, Warning, TEXT("deltatime is 0 or below. Friction speed requires deltatime"));
					} else {
						const float ParticleMovementSquared = ParticleVector.SizeSquared() / SquaredDeltaTime;
					}
					TotalParticleMovementSquared += ParticleMovementSquared;

					if (bDrawDebug) {
						DrawDebugDirectionalArrow(
									World,           // The world context
									WorldPos,        // Where the movement started
									PrevWorldPos,          // Where the movement ended
									10.0f,                // Size of the arrow head
									FColor::Red,          // Color
									false,                // Persistent (true = stays forever, false = one frame)
									-1.f,                 // Lifetime (use -1 if drawing every tick)
									SDPG_Foreground,                    // Depth priority
									0.3f                  // Thickness of the line
						);
					}
				}
				else
				{
					if (bDrawDebug) {
						DrawDebugDirectionalArrow(
									World,           // The world context
									WorldPos,        // Where the movement started
									PrevWorldPos,          // Where the movement ended
									10.0f,                // Size of the arrow head
									FColor::Cyan,          // Color
									false,                // Persistent (true = stays forever, false = one frame)
									-1.f,                 // Lifetime (use -1 if drawing every tick)
									SDPG_Foreground,                    // Depth priority
									0.3f                  // Thickness of the line
						);
					}
				}
			}

			StateSubsystem->SetPreviousContactingMeshTransform(ContactingMesh, ContactingMeshTransform);

		}

		if (NumContactingVerticies > 0)
		{
			CurrentClothData.FrictionSpeed = FMath::Sqrt(TotalParticleMovementSquared) / NumContactingVerticies;
		}
		CurrentClothData.FrictionContact = (float)NumContactingVerticies / (float)Positions.Num();


		Output.ClothData.Add(CurrentClothData);

		// PrevActorTransform = ActorTransform;

		UE_LOG(LogTemp, Warning, TEXT("Name: %s"), *CurrentClothData.ClothName.ToString());
		UE_LOG(LogTemp, Warning, TEXT("Friction Contact Amount: %f"), CurrentClothData.FrictionContact);
		UE_LOG(LogTemp, Warning, TEXT("Friction Average Speed: %f"), CurrentClothData.FrictionSpeed);

	}

	StateSubsystem->SetPreviousClothSimData(SimulatedSkeletalMesh, ClothSimulData);
	StateSubsystem->SetPreviousClothMeshTransform(SimulatedSkeletalMesh, ActorTransform);

	return Output;

	// TODO: previous actor transform and delta time in the state subsystem
}

bool UChaosClothRTPCFunctionsBPLibrary::IsVertexTouching(const FVector& VertexPos, UMeshComponent* ContactingMesh, const float VertexTouchRadius)
{
	float RadiusSqr = VertexTouchRadius * VertexTouchRadius;

	FClosestPointOnPhysicsAsset ClosestPointPhysics;
	FVector ClosestPointCollision;
	float DistanceSqr = -1.0;
	// This GetClosestPointOnPhysicsAsset requires... the respective point, ???, an whether or not to approximate


	if (USkeletalMeshComponent* SkelMesh = Cast<USkeletalMeshComponent>(ContactingMesh))
	{
		// This returns a squared number because it uses the pythagorean therum to calculate the distance.
		// The true distance requires a square root, as per the equation. but square root is an expensive operation.
		DistanceSqr = SkelMesh->GetClosestPointOnPhysicsAsset(VertexPos, ClosestPointPhysics, true);
	}
	else if (UStaticMeshComponent* StaticMesh = Cast<UStaticMeshComponent>(ContactingMesh))
	{
		DistanceSqr = StaticMesh->GetDistanceToCollision(VertexPos, ClosestPointCollision);
	}

	// less than 0 is an error. 0 is inside the mesh
	if (DistanceSqr >= 0.0f && DistanceSqr <= RadiusSqr)
	{
		return true;
	}

	return false;
}