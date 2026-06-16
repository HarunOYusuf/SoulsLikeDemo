#include "LockOnComponent.h"
#include "Targetable.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h" 

ULockOnComponent::ULockOnComponent()
{
	PrimaryComponentTick.bCanEverTick = true; // needed to keep the camera on the target
}

void ULockOnComponent::BeginPlay()
{
	Super::BeginPlay();
	SetLockedMovementMode(false);
}

void ULockOnComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!CurrentTarget)
	{
		return;
	}

	// Drop the lock if the target has died or moved out of range
	if (!IsTargetValid(CurrentTarget))
	{
		ClearTarget();
		return;
	}

	APlayerController* PC = GetOwnerController();
	ACharacter* OwnerChar = GetOwnerCharacter();
	if (!PC || !OwnerChar)
	{
		return;
	}

	// Point the camera/controller at the target
	const FVector FocusLocation = ITargetable::Execute_GetLockOnLocation(CurrentTarget);
	const FVector EyeLocation = OwnerChar->GetActorLocation();
	FRotator LookAt = (FocusLocation - EyeLocation).Rotation();
	LookAt.Pitch = LockOnCameraPitch; // fixed height instead of aiming at the target's feet

	const FRotator Smoothed = FMath::RInterpTo(PC->GetControlRotation(), LookAt, DeltaTime, CameraInterpSpeed);
	PC->SetControlRotation(Smoothed);
}

void ULockOnComponent::ToggleLockOn()
{
	if (CurrentTarget)
	{
		ClearTarget();
	}
	else if (AActor* Best = FindBestTarget())
	{
		SetTarget(Best);
	}
}

AActor* ULockOnComponent::FindBestTarget() const
{
	ACharacter* OwnerChar = GetOwnerCharacter();
	APlayerController* PC = GetOwnerController();
	if (!OwnerChar || !PC)
	{
		return nullptr;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector ViewForward = ViewRotation.Vector();

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(OwnerChar);

	GetWorld()->OverlapMultiByChannel(
		Overlaps,
		OwnerChar->GetActorLocation(),
		FQuat::Identity,
		ECC_Pawn,
		FCollisionShape::MakeSphere(MaxLockOnDistance),
		Params);

	AActor* Best = nullptr;
	float BestDot = MinViewDot;

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (!IsTargetValid(Candidate))
		{
			continue;
		}

		const FVector ToCandidate = (Candidate->GetActorLocation() - ViewLocation).GetSafeNormal();
		const float Dot = FVector::DotProduct(ViewForward, ToCandidate);
		if (Dot > BestDot) // most centred in view wins
		{
			BestDot = Dot;
			Best = Candidate;
		}
	}

	return Best;
}

bool ULockOnComponent::IsTargetValid(AActor* Target) const
{
	if (!Target || !Target->Implements<UTargetable>())
	{
		return false;
	}
	if (!ITargetable::Execute_CanBeTargeted(Target))
	{
		return false;
	}

	ACharacter* OwnerChar = GetOwnerCharacter();
	if (!OwnerChar)
	{
		return false;
	}

	const float DistSq = FVector::DistSquared(OwnerChar->GetActorLocation(), Target->GetActorLocation());
	return DistSq <= FMath::Square(MaxLockOnDistance);
}

void ULockOnComponent::SetTarget(AActor* NewTarget)
{
	CurrentTarget = NewTarget;
	SetLockedMovementMode(true);
	OnTargetChanged.Broadcast(CurrentTarget);
}

void ULockOnComponent::ClearTarget()
{
	CurrentTarget = nullptr;
	SetLockedMovementMode(false);
	OnTargetChanged.Broadcast(nullptr);
}

void ULockOnComponent::SetLockedMovementMode(bool bLocked)
{
	ACharacter* OwnerChar = GetOwnerCharacter();
	if (!OwnerChar)
	{
		return;
	}

	UCharacterMovementComponent* Movement = OwnerChar->GetCharacterMovement();
	if (!Movement)
	{
		return;
	}

	if (bLocked)
	{
		// Strafe: face the target
		Movement->bOrientRotationToMovement = false;
		Movement->bUseControllerDesiredRotation = true;
	}
	else
	{
		// Free roam: face movement direction
		Movement->bOrientRotationToMovement = true;
		Movement->bUseControllerDesiredRotation = false;
	}
}

ACharacter* ULockOnComponent::GetOwnerCharacter() const
{
	return Cast<ACharacter>(GetOwner());
}

APlayerController* ULockOnComponent::GetOwnerController() const
{
	if (ACharacter* OwnerChar = GetOwnerCharacter())
	{
		return Cast<APlayerController>(OwnerChar->GetController());
	}
	return nullptr;
}