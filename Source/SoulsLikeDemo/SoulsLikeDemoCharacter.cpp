// Copyright Epic Games, Inc. All Rights Reserved.

#include "SoulsLikeDemoCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "LockOnComponent.h"
#include "HealthComponent.h"
#include "StaminaComponent.h"
#include "SoulsLikeDemo.h"

ASoulsLikeDemoCharacter::ASoulsLikeDemoCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Gameplay components
	LockOnComponent = CreateDefaultSubobject<ULockOnComponent>(TEXT("LockOnComponent"));
	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
	StaminaComponent = CreateDefaultSubobject<UStaminaComponent>(TEXT("StaminaComponent"));

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

void ASoulsLikeDemoCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {

		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASoulsLikeDemoCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &ASoulsLikeDemoCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASoulsLikeDemoCharacter::Look);

		// Dodging
		EnhancedInputComponent->BindAction(DodgeAction, ETriggerEvent::Started, this, &ASoulsLikeDemoCharacter::Dodge);

		// Lock-on
		EnhancedInputComponent->BindAction(LockOnAction, ETriggerEvent::Started, LockOnComponent, &ULockOnComponent::ToggleLockOn);
	}
	else
	{
		UE_LOG(LogSoulsLikeDemo, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void ASoulsLikeDemoCharacter::Move(const FInputActionValue& Value)
{
	FVector2D MovementVector = Value.Get<FVector2D>();
	DoMove(MovementVector.X, MovementVector.Y);
}

void ASoulsLikeDemoCharacter::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void ASoulsLikeDemoCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void ASoulsLikeDemoCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void ASoulsLikeDemoCharacter::DoJumpStart()
{
	Jump();
}

void ASoulsLikeDemoCharacter::DoJumpEnd()
{
	StopJumping();
}

void ASoulsLikeDemoCharacter::Dodge()
{
	if (bIsDodging || !GetCharacterMovement()->IsMovingOnGround())
	{
		return;
	}

	UAnimMontage* MontageToPlay = SelectDodgeMontage();
	if (!MontageToPlay)
	{
		return;
	}

	// Low/empty stamina -> slow, vulnerable stumble (no i-frames later). Otherwise a clean roll.
	const bool bExhaustedRoll = !StaminaComponent || StaminaComponent->CurrentStamina < ExhaustedStaminaThreshold;
	bRollHasIFrames = !bExhaustedRoll;

	const float PlayRate = bExhaustedRoll ? ExhaustedDodgePlayRate : DodgePlayRate;

	bIsDodging = true;

	const float Duration = PlayAnimMontage(MontageToPlay, PlayRate);
	if (Duration <= 0.f)
	{
		bIsDodging = false;
		return;
	}

	// Spend stamina (clamps at 0, so a stumble at empty just stays empty)
	if (StaminaComponent)
	{
		StaminaComponent->ConsumeStamina(DodgeStaminaCost);
	}

	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		FOnMontageEnded EndDelegate;
		EndDelegate.BindUObject(this, &ASoulsLikeDemoCharacter::OnDodgeMontageEnded);
		AnimInstance->Montage_SetEndDelegate(EndDelegate, MontageToPlay);
	}
}

void ASoulsLikeDemoCharacter::OnDodgeMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	bIsDodging = false;
}

UAnimMontage* ASoulsLikeDemoCharacter::SelectDodgeMontage() const
{
	const FVector Acceleration = GetCharacterMovement()->GetCurrentAcceleration();

	if (Acceleration.IsNearlyZero())
	{
		return DodgeBackMontage;
	}

	const FVector Dir = Acceleration.GetSafeNormal();
	const float ForwardAmount = FVector::DotProduct(Dir, GetActorForwardVector());
	const float RightAmount = FVector::DotProduct(Dir, GetActorRightVector());

	if (FMath::Abs(ForwardAmount) >= FMath::Abs(RightAmount))
	{
		return (ForwardAmount >= 0.f) ? DodgeForwardMontage : DodgeBackMontage;
	}
	return (RightAmount >= 0.f) ? DodgeRightMontage : DodgeLeftMontage;
}