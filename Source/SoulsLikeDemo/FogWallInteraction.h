#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FogWallInteraction.generated.h"

class UBoxComponent;
class ABossCharacter;

/**
 * Elden Ring-style fog wall gate — single collision box.
 *
 * When the player walks close enough, the player character takes over
 * its own movement (BeginFogWallWalkThrough), the wall drops, the player
 * walks through using their normal walk animation, and when they clear
 * the wall it re-enables behind them.
 */
UCLASS()
class SOULSLIKEDEMO_API AFogWallInteraction : public AActor
{
	GENERATED_BODY()

public:
	AFogWallInteraction();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* WallCollision;

	// ── Configuration ───────────────────────────────────────────────────

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Fog Wall")
	AActor* FogWallVFXActor;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Fog Wall")
	ABossCharacter* BossRef;

	/** How close the player must be to trigger entry */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Wall", meta = (ClampMin = "50.0"))
	float InteractionRange = 250.f;

	/** How far past the wall the player must walk before it re-enables (units) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Wall", meta = (ClampMin = "50.0"))
	float ClearDistance = 200.f;

	/** Walk speed while passing through the fog */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Wall", meta = (ClampMin = "50.0"))
	float WalkThroughSpeed = 200.f;

	/** Seconds after boss death before the fog wall VFX dissolves */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fog Wall", meta = (ClampMin = "0.0"))
	float FogWallRemoveDelay = 2.0f;

private:
	bool bIsEntering = false;
	bool bPlayerInside = false;
	bool bBossDefeated = false;

	UPROPERTY()
	class ASoulsLikeDemoCharacter* EnteringPlayer = nullptr;

	FVector EnterDirection = FVector::ZeroVector;
	FTimerHandle FogRemoveHandle;

	void FinishWalkThrough();

	UFUNCTION()
	void OnBossKilled(AActor* Killer);

	void RemoveFogWall();
};