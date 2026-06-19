// Copyright Epic Games, Inc. All Rights Reserved.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "SoulsLikeDemoCharacter.generated.h"
class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UAnimMontage;
class ULockOnComponent;
class UHealthComponent;
class UStaminaComponent;
struct FInputActionValue;
DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);
/**
 *  A simple player-controllable third person character
 *  Implements a controllable orbiting camera
 */
UCLASS(abstract)
class ASoulsLikeDemoCharacter : public ACharacter
{
	GENERATED_BODY()
	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;
	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;
	/** Lock-on system */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	ULockOnComponent* LockOnComponent;
	/** Health */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UHealthComponent* HealthComponent;
	/** Stamina */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UStaminaComponent* StaminaComponent;

protected:
	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* JumpAction;
	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MoveAction;
	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* LookAction;
	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MouseLookAction;
	/** Dodge Input Action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* DodgeAction;
	/** Lock-On Input Action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* LockOnAction;

	/** Directional dodge montages, assigned in the character Blueprint */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge")
	UAnimMontage* DodgeForwardMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge")
	UAnimMontage* DodgeBackMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge")
	UAnimMontage* DodgeLeftMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge")
	UAnimMontage* DodgeRightMontage;
	/** Speed multiplier for the roll montage (tune in Blueprint) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge")
	float DodgePlayRate = 1.0f;
	/** Stamina spent per roll */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge")
	float DodgeStaminaCost = 10.f;

	/** Below this stamina, rolls become a slow, vulnerable stumble */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge")
	float ExhaustedStaminaThreshold = 10.f;

	/** Play rate for the exhausted stumble (slower than a normal roll) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge")
	float ExhaustedDodgePlayRate = 0.6f;

public:
	/** Constructor */
	ASoulsLikeDemoCharacter();
protected:
	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
protected:
	/** Called for movement input */
	void Move(const FInputActionValue& Value);
	/** Called for looking input */
	void Look(const FInputActionValue& Value);
	/** Called for dodge input */
	void Dodge();
public:
	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoMove(float Right, float Forward);
	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoLook(float Yaw, float Pitch);
	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpStart();
	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpEnd();
public:
	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }
	/** Returns LockOnComponent subobject **/
	FORCEINLINE ULockOnComponent* GetLockOnComponent() const { return LockOnComponent; }
	/** Returns HealthComponent subobject **/
	FORCEINLINE UHealthComponent* GetHealthComponent() const { return HealthComponent; }
	/** Returns StaminaComponent subobject **/
	FORCEINLINE UStaminaComponent* GetStaminaComponent() const { return StaminaComponent; }

private:
	/** True while a dodge montage is playing */
	bool bIsDodging = false;
	/** False during an exhausted stumble — the roll that won't grant i-frames once they're wired */
	bool bRollHasIFrames = true;
	/** Picks the directional dodge montage based on current input relative to facing */
	UAnimMontage* SelectDodgeMontage() const;
	/** Clears the dodge state when the montage finishes */
	UFUNCTION()
	void OnDodgeMontageEnded(UAnimMontage* Montage, bool bInterrupted);
};