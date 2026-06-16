#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LockOnComponent.generated.h"

// Fires when the locked target changes (nullptr on unlock) — for the reticle UI.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLockOnTargetChanged, AActor*, NewTarget);

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class SOULSLIKEDEMO_API ULockOnComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULockOnComponent();

	/** Toggle lock-on. Bind your input action to this. */
	UFUNCTION(BlueprintCallable, Category = "LockOn")
	void ToggleLockOn();

	UFUNCTION(BlueprintPure, Category = "LockOn")
	bool IsLockedOn() const { return CurrentTarget != nullptr; }

	UFUNCTION(BlueprintPure, Category = "LockOn")
	AActor* GetCurrentTarget() const { return CurrentTarget; }

	UPROPERTY(BlueprintAssignable, Category = "LockOn")
	FOnLockOnTargetChanged OnTargetChanged;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockOn")
	float MaxLockOnDistance = 1500.f;

	/** How far in front of the camera a candidate must be (1 = dead ahead). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockOn")
	float MinViewDot = 0.f;

	/** Camera turn speed toward the target while locked. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockOn")
	float CameraInterpSpeed = 8.f;

	/** Camera pitch while locked, in degrees. Negative looks down (keeps the camera higher). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockOn")
	float LockOnCameraPitch = -20.f;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY()
	AActor* CurrentTarget = nullptr;

	AActor* FindBestTarget() const;
	void SetTarget(AActor* NewTarget);
	void ClearTarget();
	bool IsTargetValid(AActor* Target) const;
	void SetLockedMovementMode(bool bLocked);

	class ACharacter* GetOwnerCharacter() const;
	class APlayerController* GetOwnerController() const;
};