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
#include "GameFramework/ForceFeedbackEffect.h"
#include "LockOnComponent.h"
#include "HealthComponent.h"
#include "StaminaComponent.h"
#include "SoulsLikeDemo.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "Components/AudioComponent.h"

ASoulsLikeDemoCharacter::ASoulsLikeDemoCharacter()
{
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

	LockOnComponent = CreateDefaultSubobject<ULockOnComponent>(TEXT("LockOnComponent"));
	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
	StaminaComponent = CreateDefaultSubobject<UStaminaComponent>(TEXT("StaminaComponent"));
}

void ASoulsLikeDemoCharacter::BeginPlay()
{
	Super::BeginPlay();
	OnTakeAnyDamage.AddDynamic(this, &ASoulsLikeDemoCharacter::OnDamageTaken);
	CurrentPotions = MaxPotions;

	// Auto-find the shield mesh component by name
	if (!ShieldMeshRef)
	{
		TArray<USceneComponent*> AllChildren;
		GetMesh()->GetChildrenComponents(true, AllChildren);
		for (USceneComponent* Child : AllChildren)
		{
			if (Child->GetName().Contains(TEXT("Shield")))
			{
				ShieldMeshRef = Child;
			}
			if (Child->GetName().Contains(TEXT("Sword")))
			{
				SwordMeshRef = Child;
				SSH_SwordLocation = Child->GetRelativeLocation();
				SSH_SwordRotation = Child->GetRelativeRotation();
			}
		}
	}

	// Start dungeon music
	if (DungeonMusic)
	{
		MusicComponent = NewObject<UAudioComponent>(this);
		MusicComponent->SetupAttachment(GetRootComponent());
		MusicComponent->RegisterComponent();
		MusicComponent->SetSound(DungeonMusic);
		MusicComponent->SetVolumeMultiplier(MusicVolume);
		MusicComponent->bAutoDestroy = false;
		MusicComponent->bIsUISound = true;
		MusicComponent->bAllowSpatialization = false;
		MusicComponent->Play();
	}
}

void ASoulsLikeDemoCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Fog wall walk-through: the player walks forward automatically
	if (bIsWalkingThroughFogWall)
	{
		AddMovementInput(FogWallWalkDirection, 1.0f);
		// Skip all other tick logic while walking through
		return;
	}

	if (bIsTracing) PerformWeaponTrace();

	// Auto-release heavy attack at max charge
	if (bIsCharging && (GetWorld()->GetTimeSeconds() - ChargeStartTime) >= MaxChargeTime)
	{
		StartChargeLunge();
	}

	// Failsafe: if health is zero but death hasn't triggered, force it
	if (!bIsDead && HealthComponent && HealthComponent->IsDead())
	{
		HandleDeath();
		UAnimMontage* DieMont = bIsTwoHanded ? TH_Die01Montage : Die01Montage;
		if (DieMont) PlayAnimMontage(DieMont);
	}

	// Failsafe: if stuck in air hurt loop while on the ground, force the landing
	if (bIsAirHurt && GetCharacterMovement()->IsMovingOnGround())
	{
		Landed(FHitResult());
	}

	// Failsafe: if time dilation is stuck and hitstop timer expired, restore it
	if (CustomTimeDilation < 1.0f && !GetWorldTimerManager().IsTimerActive(HitstopTimerHandle))
	{
		CustomTimeDilation = 1.0f;
	}

	// ── Footstep sounds — speed-linked interval ─────────────────────────
	if (!bIsDead && !bIsAttacking && !bIsDodging && !bIsHurt && !bIsGuardBroken
		&& !bIsUsingPotion && !bIsSwappingWeapon && !bIsLunging && !bIsCharging && !bIsAirAttacking
		&& FootstepSounds.Num() > 0 && GetCharacterMovement()->IsMovingOnGround())
	{
		const float Speed = GetVelocity().Size2D();
		if (Speed > FootstepSpeedThreshold)
		{
			// Recalculate desired interval at current speed — keeps timer honest during acceleration
			const float DesiredInterval = FMath::Clamp(FootstepBaseInterval * (FootstepReferenceSpeed / Speed), 0.15f, 1.0f);
			if (FootstepTimer > DesiredInterval)
				FootstepTimer = DesiredInterval;

			FootstepTimer -= DeltaTime;
			if (FootstepTimer <= 0.f)
			{
				// Pick a random footstep, avoiding the same one twice in a row
				int32 Index = FMath::RandRange(0, FootstepSounds.Num() - 1);
				if (FootstepSounds.Num() > 1 && Index == LastFootstepIndex)
					Index = (Index + 1) % FootstepSounds.Num();
				LastFootstepIndex = Index;

				if (FootstepSounds[Index])
				{
					const float Pitch = FMath::RandRange(1.f - FootstepPitchVariation, 1.f + FootstepPitchVariation);
					UGameplayStatics::PlaySoundAtLocation(this, FootstepSounds[Index],
						GetActorLocation(), FootstepVolume, Pitch);
				}

				// Interval scales inversely with speed — faster = shorter gaps
				FootstepTimer = FMath::Clamp(FootstepBaseInterval * (FootstepReferenceSpeed / Speed), 0.15f, 1.0f);
			}
		}
		else
		{
			// Not moving fast enough — reset timer so next step plays immediately on move
			FootstepTimer = 0.f;
		}
	}
}

// == TakeDamage ===============================================================

float ASoulsLikeDemoCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsDead) return 0.f;

	LastOriginalDamage = DamageAmount;
	bLastHitWasGuarded = false;
	bLastHitCausedGuardBreak = false;

	if (bIsGuarding && !bIsGuardBroken)
	{
		const float StaminaCost = DamageAmount * GuardStaminaCostMultiplier;
		if (StaminaComponent) StaminaComponent->ConsumeStamina(StaminaCost);

		if (StaminaComponent && StaminaComponent->IsExhausted())
		{
			bLastHitCausedGuardBreak = true;
			bIsGuarding = false;
			if (StaminaComponent) StaminaComponent->SetRegenPaused(false);
			return Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
		}
		else
		{
			bLastHitWasGuarded = true;
			const float Reduction = bIsTwoHanded ? TH_GuardDamageReduction : GuardDamageReduction;
			const float ChipDamage = DamageAmount * (1.f - Reduction);
			return Super::TakeDamage(ChipDamage, DamageEvent, EventInstigator, DamageCauser);
		}
	}

	return Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
}

// == Weapon Trace =============================================================

void ASoulsLikeDemoCharacter::StartWeaponTrace(FName StartSocket, FName EndSocket)
{
	bIsTracing = true; CurrentTraceStart = StartSocket; CurrentTraceEnd = EndSocket;
	HitActorsThisSwing.Empty();

	// Sword swing whoosh with random pick and pitch
	if (SwordSwingSounds.Num() > 0)
	{
		USoundBase* S = SwordSwingSounds[FMath::RandRange(0, SwordSwingSounds.Num() - 1)];
		if (S) UGameplayStatics::PlaySoundAtLocation(this, S, GetActorLocation(),
			SwordSwingVolume, FMath::RandRange(0.85f, 1.15f));
	}

	// Activate sword trail
	if (SwordTrailVFX && !ActiveSwordTrail)
	{
		ActiveSwordTrail = UGameplayStatics::SpawnEmitterAttached(
			SwordTrailVFX, GetMesh(), CurrentTraceEnd,
			FVector::ZeroVector, FRotator::ZeroRotator,
			EAttachLocation::SnapToTarget, true);
	}
}

void ASoulsLikeDemoCharacter::EndWeaponTrace()
{
	bIsTracing = false; HitActorsThisSwing.Empty();

	// Deactivate sword trail
	if (ActiveSwordTrail)
	{
		ActiveSwordTrail->DeactivateSystem();
		ActiveSwordTrail = nullptr;
	}
}

void ASoulsLikeDemoCharacter::PerformWeaponTrace()
{
	USkeletalMeshComponent* CharMesh = GetMesh();
	if (!CharMesh) return;
	const FVector Start = CharMesh->GetSocketLocation(CurrentTraceStart);
	const FVector End = CharMesh->GetSocketLocation(CurrentTraceEnd);
	FCollisionQueryParams Params; Params.AddIgnoredActor(this);
	TArray<FHitResult> Hits;
	const bool bHit = GetWorld()->SweepMultiByChannel(Hits, Start, End, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(TraceRadius), Params);
	if (bShowTraceDebug)
	{
		const FColor C = bHit ? FColor::Red : FColor::Green;
		DrawDebugLine(GetWorld(), Start, End, C, false, 0.1f, 0, 2.f);
		DrawDebugSphere(GetWorld(), Start, TraceRadius, 8, C, false, 0.1f);
		DrawDebugSphere(GetWorld(), End, TraceRadius, 8, C, false, 0.1f);
	}
	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (!HitActor || HitActorsThisSwing.Contains(HitActor)) continue;
		HitActorsThisSwing.Add(HitActor);
		const float DmgToApply = bIsLunging ? CurrentHeavyDamage : WeaponDamage;
		UGameplayStatics::ApplyDamage(HitActor, DmgToApply, GetController(), this, nullptr);

		// Only spawn blood and hitstop on enemies with health (not walls, props, etc.)
		UHealthComponent* TargetHealth = HitActor->FindComponentByClass<UHealthComponent>();
		if (TargetHealth)
		{
			// Blood at the exact hit point
			if (BloodHitVFX)
			{
				const FRotator BloodDir = (Hit.ImpactPoint - GetActorLocation()).Rotation();
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), BloodHitVFX,
					Hit.ImpactPoint, BloodDir, FVector(BloodVFXScale));
			}

			// Hit impact sound with random pick and pitch
			if (HitImpactSounds.Num() > 0)
			{
				USoundBase* S = HitImpactSounds[FMath::RandRange(0, HitImpactSounds.Num() - 1)];
				if (S) UGameplayStatics::PlaySoundAtLocation(this, S, Hit.ImpactPoint,
					HitImpactVolume, FMath::RandRange(0.9f, 1.1f));
			}

			// Hitstop — player hitting an enemy
			ApplyHitstop(HitActor);
		}

		if (bShowTraceDebug) DrawDebugSphere(GetWorld(), Hit.ImpactPoint, 10.f, 8, FColor::Yellow, false, 1.0f);
	}
}

// == Input Setup ==============================================================

void ASoulsLikeDemoCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EIC->BindAction(JumpAction, ETriggerEvent::Started, this, &ASoulsLikeDemoCharacter::DoJumpStart);
		EIC->BindAction(JumpAction, ETriggerEvent::Completed, this, &ASoulsLikeDemoCharacter::DoJumpEnd);
		EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASoulsLikeDemoCharacter::Move);
		EIC->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &ASoulsLikeDemoCharacter::Look);
		EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASoulsLikeDemoCharacter::Look);
		EIC->BindAction(DodgeAction, ETriggerEvent::Started, this, &ASoulsLikeDemoCharacter::Dodge);
		EIC->BindAction(AttackAction, ETriggerEvent::Started, this, &ASoulsLikeDemoCharacter::OnAttackPressed);
		EIC->BindAction(GuardAction, ETriggerEvent::Started, this, &ASoulsLikeDemoCharacter::OnGuardPressed);
		EIC->BindAction(GuardAction, ETriggerEvent::Completed, this, &ASoulsLikeDemoCharacter::OnGuardReleased);
		EIC->BindAction(PotionAction, ETriggerEvent::Started, this, &ASoulsLikeDemoCharacter::UsePotion);
		EIC->BindAction(SwapWeaponAction, ETriggerEvent::Started, this, &ASoulsLikeDemoCharacter::SwapWeaponStyle);
		EIC->BindAction(HeavyAttackAction, ETriggerEvent::Started, this, &ASoulsLikeDemoCharacter::OnHeavyAttackPressed);
		EIC->BindAction(HeavyAttackAction, ETriggerEvent::Completed, this, &ASoulsLikeDemoCharacter::OnHeavyAttackReleased);
		EIC->BindAction(LockOnAction, ETriggerEvent::Started, LockOnComponent, &ULockOnComponent::ToggleLockOn);
	}
}

void ASoulsLikeDemoCharacter::Move(const FInputActionValue& Value) { DoMove(Value.Get<FVector2D>().X, Value.Get<FVector2D>().Y); }
void ASoulsLikeDemoCharacter::Look(const FInputActionValue& Value) { DoLook(Value.Get<FVector2D>().X, Value.Get<FVector2D>().Y); }

void ASoulsLikeDemoCharacter::DoMove(float Right, float Forward)
{
	if (!GetController()) return;
	if (bIsDead || bIsHurt || bIsGuardBroken || bIsSwappingWeapon || bIsWalkingThroughFogWall) return;
	const FRotator YawRot(0, GetController()->GetControlRotation().Yaw, 0);
	AddMovementInput(FRotationMatrix(YawRot).GetUnitAxis(EAxis::X), Forward);
	AddMovementInput(FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y), Right);
}

void ASoulsLikeDemoCharacter::DoLook(float Yaw, float Pitch)
{
	if (!GetController()) return;
	if (bIsWalkingThroughFogWall) return;
	AddControllerYawInput(Yaw); AddControllerPitchInput(Pitch);
}

void ASoulsLikeDemoCharacter::DoJumpStart()
{
	if (bIsDodging || bIsHurt || bIsGuardBroken || bIsWalkingThroughFogWall || bIsAttacking || bIsUsingPotion || bIsSwappingWeapon) return;
	Jump();
}
void ASoulsLikeDemoCharacter::DoJumpEnd() { StopJumping(); }

// == Guard ====================================================================

void ASoulsLikeDemoCharacter::OnGuardPressed()
{
	if (bIsDodging || bIsDead || bIsHurt || bIsGuardBroken || bIsUsingPotion || bIsWalkingThroughFogWall) return;
	if (bIsAttacking) { HandleAttackInput(true); return; }

	bIsGuarding = true;
	if (StaminaComponent) StaminaComponent->SetRegenPaused(true);

	// 2H: skip guard begin montage — let the blendspace handle it directly
	// so the feet keep moving naturally. SSH: play the shield raise montage.
	if (!bIsTwoHanded)
	{
		if (GuardBeginMontage)
		{
			PlayAnimMontage(GuardBeginMontage);
			if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
			{
				FOnMontageEnded D; D.BindUObject(this, &ASoulsLikeDemoCharacter::OnGuardBeginMontageEnded); AI->Montage_SetEndDelegate(D, GuardBeginMontage);
			}
		}
	}
}

void ASoulsLikeDemoCharacter::OnGuardBeginMontageEnded(UAnimMontage* M, bool bI)
{
	// Guard blendspace handles idle/movement via AnimBP
}

void ASoulsLikeDemoCharacter::OnGuardReleased()
{
	if (!bIsGuarding) return;
	bIsGuarding = false;
	if (StaminaComponent) StaminaComponent->SetRegenPaused(false);

	// Don't play guard end if a guard hit reaction is still playing
	if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
	{
		if (GuardHitLightMontage && AI->Montage_IsPlaying(GuardHitLightMontage)) return;
		if (GuardHitHeavyMontage && AI->Montage_IsPlaying(GuardHitHeavyMontage)) return;
		if (TH_GuardHitLightMontage && AI->Montage_IsPlaying(TH_GuardHitLightMontage)) return;
		if (TH_GuardHitHeavyMontage && AI->Montage_IsPlaying(TH_GuardHitHeavyMontage)) return;
	}

	if (!bIsAttacking)
	{
		UAnimMontage* EndMontage = bIsTwoHanded ? TH_GuardEndMontage : GuardEndMontage;
		if (EndMontage) PlayAnimMontage(EndMontage);
	}
}

void ASoulsLikeDemoCharacter::PlayGuardBreak()
{
	// Guard break shatter
	if (GuardBreakSound)
		UGameplayStatics::PlaySoundAtLocation(this, GuardBreakSound, GetActorLocation(), DefenceSoundVolume);
	bIsGuardBroken = true; bIsGuarding = false; bIsHurt = true;
	PlayRumble(HeavyRumble);
	if (StaminaComponent) StaminaComponent->SetRegenPaused(false);
	if (UAnimInstance* AI = GetMesh()->GetAnimInstance()) AI->Montage_Stop(0.1f);

	// Guard break spark (bigger)
	if (GuardBreakSparkVFX)
	{
		const FVector Loc = GetMesh()->GetSocketLocation(FName("hand_l"));
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), GuardBreakSparkVFX, Loc, FRotator::ZeroRotator, FVector(BloodVFXScale * 1.5f));
	}

	UAnimMontage* StunMontage = bIsTwoHanded ? TH_GuardBreakStunMontage : GuardBreakStunMontage;
	if (StunMontage)
	{
		GetCharacterMovement()->DisableMovement();
		PlayAnimMontage(StunMontage);
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
		{
			FOnMontageEnded D; D.BindUObject(this, &ASoulsLikeDemoCharacter::OnGuardBreakStunEnded); AI->Montage_SetEndDelegate(D, StunMontage);
		}
	}
}

void ASoulsLikeDemoCharacter::OnGuardBreakStunEnded(UAnimMontage* M, bool bI)
{
	if (bIsDead) return; // Don't play recovery if dead — death anim takes priority

	UAnimMontage* EndMontage = bIsTwoHanded ? TH_StunEndMontage : StunEndMontage;
	if (EndMontage)
	{
		PlayAnimMontage(EndMontage);
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
		{
			FOnMontageEnded D; D.BindUObject(this, &ASoulsLikeDemoCharacter::OnStunEndEnded); AI->Montage_SetEndDelegate(D, EndMontage);
		}
	}
	else { bIsGuardBroken = false; bIsHurt = false; }
}

void ASoulsLikeDemoCharacter::OnStunEndEnded(UAnimMontage* M, bool bI)
{
	if (bIsDead) return;
	bIsGuardBroken = false;
	bIsHurt = false;
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}

void ASoulsLikeDemoCharacter::PlayGuardHitReaction(float OriginalDamage)
{
	PlayRumble(MediumRumble);
	// Block sound — 2H uses sword block (single sound, pitch-shifted), SSH uses shield block (random from array)
	if (bIsTwoHanded)
	{
		if (SwordBlockSound)
			UGameplayStatics::PlaySoundAtLocation(this, SwordBlockSound, GetActorLocation(),
				SwordBlockVolume, FMath::RandRange(SwordBlockPitchMin, SwordBlockPitchMax));
	}
	else
	{
		if (ShieldBlockSounds.Num() > 0)
		{
			USoundBase* S = ShieldBlockSounds[FMath::RandRange(0, ShieldBlockSounds.Num() - 1)];
			if (S) UGameplayStatics::PlaySoundAtLocation(this, S, GetActorLocation(),
				ShieldBlockVolume, FMath::RandRange(0.95f, 1.05f));
		}
	}
	const bool bHeavy = OriginalDamage >= HeavyDamageThreshold;
	UAnimMontage* Montage;
	if (bIsTwoHanded)
		Montage = bHeavy ? TH_GuardHitHeavyMontage : TH_GuardHitLightMontage;
	else
		Montage = bHeavy ? GuardHitHeavyMontage : GuardHitLightMontage;

	// Spawn block spark at shield
	if (BlockSparkVFX)
	{
		const FVector Loc = GetMesh()->GetSocketLocation(FName("hand_l"));
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), BlockSparkVFX, Loc, FRotator::ZeroRotator, FVector(BloodVFXScale));
	}

	if (Montage)
	{
		PlayAnimMontage(Montage);
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
		{
			FOnMontageEnded D; D.BindUObject(this, &ASoulsLikeDemoCharacter::OnGuardHitEnded); AI->Montage_SetEndDelegate(D, Montage);
		}
	}
}

void ASoulsLikeDemoCharacter::OnGuardHitEnded(UAnimMontage* M, bool bI)
{
	// Guard blendspace resumes automatically
}

// == Dodge ====================================================================

void ASoulsLikeDemoCharacter::Dodge()
{
	if (bIsDead || bIsGuardBroken || bIsUsingPotion || bIsSwappingWeapon || bIsLunging || bIsWalkingThroughFogWall) return;
	if (!GetCharacterMovement()->IsMovingOnGround()) return;

	// Cancel charge if dodging during it
	if (bIsCharging)
	{
		bIsCharging = false;
		bIsAttacking = false;
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance()) AI->Montage_Stop(0.1f);
	}

	// Allow dodge to chain into another dodge after the chain window opens
	if (bIsDodging)
	{
		if (!bCanChainDodge) return;
		// Stop current dodge to start a new one
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance()) AI->Montage_Stop(0.05f);
		bIsDodging = false;
		if (HealthComponent) HealthComponent->SetInvulnerable(false);
	}

	// Allow dodge to cancel hit reactions after the hurt cancel window opens
	if (bIsHurt && !bKnockdownFromHeavyOrAir)
	{
		if (!bCanCancelHurt) return;
		// Cancel the hurt animation
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance()) AI->Montage_Stop(0.05f);
		bIsHurt = false;
		bCanCancelHurt = false;
		GetWorldTimerManager().ClearTimer(HurtCancelTimerHandle);
	}
	else if (bIsHurt)
	{
		// Can't dodge out of knockdowns or getups — those have invulnerability instead
		return;
	}

	if (bIsAttacking)
	{
		if (!bDodgeCancelWindowOpen) return;
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance()) AI->Montage_Stop(0.1f);
		bIsAttacking = false;
		bIsAirAttacking = false;
		EndWeaponTrace(); ResetCombo();
	}

	if (bIsGuarding)
	{
		bIsGuarding = false;
		if (StaminaComponent) StaminaComponent->SetRegenPaused(false);
	}

	UAnimMontage* MontageToPlay = SelectDodgeMontage();
	if (!MontageToPlay) return;

	const bool bExhaustedRoll = !StaminaComponent || StaminaComponent->CurrentStamina < ExhaustedStaminaThreshold;
	bRollHasIFrames = !bExhaustedRoll;
	bIsDodging = true;
	bCanChainDodge = false;

	// Dodge roll sound
	if (DodgeRollSound)
		UGameplayStatics::PlaySoundAtLocation(this, DodgeRollSound, GetActorLocation(),
			DefenceSoundVolume, FMath::RandRange(0.95f, 1.05f));

	if (bRollHasIFrames && HealthComponent)
	{
		HealthComponent->SetInvulnerable(true);
	}

	const float Duration = PlayAnimMontage(MontageToPlay, bExhaustedRoll ? ExhaustedDodgePlayRate : DodgePlayRate);
	if (Duration <= 0.f) { bIsDodging = false; if (HealthComponent) HealthComponent->SetInvulnerable(false); return; }
	if (StaminaComponent) StaminaComponent->ConsumeStamina(DodgeStaminaCost);

	// Start dodge chain timer
	GetWorldTimerManager().SetTimer(DodgeChainTimerHandle, this,
		&ASoulsLikeDemoCharacter::OpenDodgeChainWindow, DodgeChainDelay, false);

	if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
	{
		FOnMontageEnded D; D.BindUObject(this, &ASoulsLikeDemoCharacter::OnDodgeMontageEnded); AI->Montage_SetEndDelegate(D, MontageToPlay);
	}
}

void ASoulsLikeDemoCharacter::OnDodgeMontageEnded(UAnimMontage* M, bool bI)
{
	bIsDodging = false;
	bCanChainDodge = false;
	if (HealthComponent) HealthComponent->SetInvulnerable(false);
	GetWorldTimerManager().ClearTimer(DodgeChainTimerHandle);
}
void ASoulsLikeDemoCharacter::OpenDodgeCancelWindow() { bDodgeCancelWindowOpen = true; }
void ASoulsLikeDemoCharacter::OpenDodgeChainWindow() { bCanChainDodge = true; }
void ASoulsLikeDemoCharacter::OpenHurtCancelWindow() { bCanCancelHurt = true; }

UAnimMontage* ASoulsLikeDemoCharacter::SelectDodgeMontage() const
{
	const FVector Acc = GetCharacterMovement()->GetCurrentAcceleration();
	if (Acc.IsNearlyZero())
		return bIsTwoHanded ? TH_DodgeForwardMontage : DodgeForwardMontage;

	const FVector Dir = Acc.GetSafeNormal();
	const float F = FVector::DotProduct(Dir, GetActorForwardVector());
	const float R = FVector::DotProduct(Dir, GetActorRightVector());

	if (FMath::Abs(F) >= FMath::Abs(R))
	{
		if (F >= 0.f) return bIsTwoHanded ? TH_DodgeForwardMontage : DodgeForwardMontage;
		return bIsTwoHanded ? TH_DodgeBackMontage : DodgeBackMontage;
	}
	if (R >= 0.f) return bIsTwoHanded ? TH_DodgeRightMontage : DodgeRightMontage;
	return bIsTwoHanded ? TH_DodgeLeftMontage : DodgeLeftMontage;
}

// == Attack / Combo ===========================================================

void ASoulsLikeDemoCharacter::OnAttackPressed()
{
	if (bIsDead || bIsGuardBroken || bIsUsingPotion || bIsSwappingWeapon || bIsWalkingThroughFogWall) return;
	if (bIsDodging)
	{
		if (!bCanChainDodge) return;
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance()) AI->Montage_Stop(0.05f);
		bIsDodging = false;
		bCanChainDodge = false;
		if (HealthComponent) HealthComponent->SetInvulnerable(false);
		GetWorldTimerManager().ClearTimer(DodgeChainTimerHandle);
	}

	// Allow attack to cancel a light hurt reaction
	if (bIsHurt && !bKnockdownFromHeavyOrAir)
	{
		if (!bCanCancelHurt) return;
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance()) AI->Montage_Stop(0.05f);
		bIsHurt = false;
		bCanCancelHurt = false;
		GetWorldTimerManager().ClearTimer(HurtCancelTimerHandle);
	}
	else if (bIsHurt) return;

	const bool bShield = bIsGuarding;
	if (bIsGuarding)
	{
		bIsGuarding = false;
		if (StaminaComponent) StaminaComponent->SetRegenPaused(false);
	}

	// Air attack — jump + attack always triggers air attack, even mid-combo
	if (!GetCharacterMovement()->IsMovingOnGround() && !bIsAirAttacking)
	{
		StartAirAttack();
		return;
	}

	HandleAttackInput(bShield);
}

void ASoulsLikeDemoCharacter::HandleAttackInput(bool bShield)
{
	if (bIsAttacking)
	{
		if (!bComboWindowOpen) return;
		ComboIndex++;
		if (ComboIndex >= FMath::Max(SwordComboMontages.Num(), ShieldComboMontages.Num())) { ResetCombo(); return; }
		EndWeaponTrace();
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance()) AI->Montage_Stop(ComboBlendTime);
		GetWorldTimerManager().ClearTimer(ComboWindowTimerHandle);
		GetWorldTimerManager().ClearTimer(DodgeCancelTimerHandle);
		PlayComboMontage(bShield);
		return;
	}
	PlayComboMontage(bShield);
}

void ASoulsLikeDemoCharacter::PlayComboMontage(bool bShield)
{
	// 2H mode: always use TH_ComboMontages, no shield attacks
	const TArray<UAnimMontage*>& M = bIsTwoHanded ? TH_ComboMontages : (bShield ? ShieldComboMontages : SwordComboMontages);
	if (ComboIndex >= M.Num() || !M[ComboIndex]) { ResetCombo(); return; }

	const float Cost = bIsTwoHanded ? TH_StaminaCost : (bShield ? ShieldStaminaCost : SwordStaminaCost);
	bool bExhaustedAttack = false;
	if (StaminaComponent)
	{
		if (!StaminaComponent->ConsumeStamina(Cost))
		{
			// Not enough stamina — attack still goes through but slower
			bExhaustedAttack = true;
			StaminaComponent->ConsumeStamina(StaminaComponent->CurrentStamina); // drain whatever's left
		}
	}

	// Face the lock-on target when attacking
	if (LockOnComponent && LockOnComponent->IsLockedOn())
	{
		if (AActor* Target = LockOnComponent->GetCurrentTarget())
		{
			const FVector Dir = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
			SetActorRotation(FRotator(0.f, Dir.Rotation().Yaw, 0.f));
		}
	}

	bIsAttacking = true; bComboWindowOpen = false; bDodgeCancelWindowOpen = false;
	const float Rate = bExhaustedAttack ? ExhaustedAttackPlayRate : 1.0f;
	const float Dur = PlayAnimMontage(M[ComboIndex], Rate);
	if (Dur <= 0.f) { ResetCombo(); return; }

	// Shield attack sound — plays on every shield combo hit
	if (bShield && ShieldBashSound)
		UGameplayStatics::PlaySoundAtLocation(this, ShieldBashSound, GetActorLocation(),
			ShieldBashVolume, FMath::RandRange(0.9f, 1.1f));

	GetWorldTimerManager().SetTimer(ComboWindowTimerHandle, this, &ASoulsLikeDemoCharacter::OpenComboWindow, ComboWindowDelay, false);
	GetWorldTimerManager().SetTimer(DodgeCancelTimerHandle, this, &ASoulsLikeDemoCharacter::OpenDodgeCancelWindow, DodgeCancelDelay, false);

	if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
	{
		FOnMontageEnded D; D.BindUObject(this, &ASoulsLikeDemoCharacter::OnAttackMontageEnded); AI->Montage_SetEndDelegate(D, M[ComboIndex]);
	}
}

void ASoulsLikeDemoCharacter::OpenComboWindow() { bComboWindowOpen = true; }

void ASoulsLikeDemoCharacter::OnAttackMontageEnded(UAnimMontage* M, bool bI)
{
	if (bI && bIsAttacking) return;
	EndWeaponTrace(); ResetCombo();
}

void ASoulsLikeDemoCharacter::ResetCombo()
{
	ComboIndex = 0; bIsAttacking = false; bComboWindowOpen = false;
	bComboQueued = false; bQueuedAsShield = false; bDodgeCancelWindowOpen = false;
	GetWorldTimerManager().ClearTimer(ComboWindowTimerHandle);
	GetWorldTimerManager().ClearTimer(DodgeCancelTimerHandle);
}

// == Hurt / Death =============================================================

void ASoulsLikeDemoCharacter::InterruptActions()
{
	if (bIsAttacking) { EndWeaponTrace(); ResetCombo(); }
	if (bIsGuarding) { bIsGuarding = false; if (StaminaComponent) StaminaComponent->SetRegenPaused(false); }
	if (bIsDodging) { bIsDodging = false; if (HealthComponent) HealthComponent->SetInvulnerable(false); }
	if (bIsUsingPotion) { bIsUsingPotion = false; GetWorldTimerManager().ClearTimer(PotionHealTimerHandle); }
	if (bIsCharging) { bIsCharging = false; }
	if (bIsLunging) { bIsLunging = false; }
	if (bIsAirAttacking) { bIsAirAttacking = false; }
	bIsHurt = false;
	bCanCancelHurt = false;
	bCanChainDodge = false;
	bKnockdownFromHeavyOrAir = false;
	GetWorldTimerManager().ClearTimer(HurtCancelTimerHandle);
	GetWorldTimerManager().ClearTimer(DodgeChainTimerHandle);
	// Restore movement in case it was disabled (knockdown, potion, etc.)
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	if (UAnimInstance* AI = GetMesh()->GetAnimInstance()) AI->Montage_Stop(0.1f);
}

void ASoulsLikeDemoCharacter::OnDamageTaken(AActor* DamagedActor, float Damage,
	const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	if (bIsDead) return;

	// Block damage while invulnerable (knockdown, dodge i-frames)
	if (HealthComponent && HealthComponent->IsInvulnerable()) return;

	// Dodge with i-frames — damage was already blocked by HealthComponent
	if (bIsDodging && bRollHasIFrames) return;

	// ── Capture current state BEFORE interrupting anything ──────────────
	const bool bJustDied = HealthComponent && HealthComponent->IsDead();
	const bool bHeavyHit = LastOriginalDamage >= HeavyDamageThreshold;
	const bool bAirborne = !GetCharacterMovement()->IsMovingOnGround();
	const bool bWasDodging = bIsDodging;
	const bool bWasGuarding = bIsGuarding || bLastHitCausedGuardBreak || bLastHitWasGuarded;

	// ═══════════════════════════════════════════════════════════════════
	//  DEATH — trumps every other animation and state
	// ═══════════════════════════════════════════════════════════════════
	if (bJustDied)
	{
		// Mark dead IMMEDIATELY — this prevents:
		// 1. The Tick failsafe from firing HandleDeath + Die01 on the next frame
		// 2. Guard break stun end callbacks from playing recovery animations
		// 3. Any input functions from working
		// We do NOT call HandleDeath() yet for fall deaths — it disables movement
		// and the player needs to physically fall to the ground first
		bIsDead = true;

		bLastHitCausedGuardBreak = false;
		bLastHitWasGuarded = false;
		InterruptActions();

		const bool bFallDeath = bHeavyHit || bAirborne || bWasDodging || bWasGuarding || bIsHurt;

		if (bFallDeath && bAirborne)
		{
			// Airborne: air hurt begin → loop → Landed() → die on floor
			// Don't call HandleDeath yet — need movement component for falling
			bKnockdownFromHeavyOrAir = true;
			PlayAirHurt();
		}
		else if (bFallDeath)
		{
			// On ground: knockdown fall → die on floor
			// Don't call HandleDeath yet — PlayGetupOrDie handles it after the fall
			bKnockdownFromHeavyOrAir = true;
			PlayHeavyHurt();
		}
		else
		{
			// Regular hit while standing on feet: immediate standing death
			HandleDeath();
			UAnimMontage* D1 = bIsTwoHanded ? TH_Die01Montage : Die01Montage;
			if (D1) PlayAnimMontage(D1);
		}
		return;
	}

	// ═══════════════════════════════════════════════════════════════════
	//  ALIVE — normal hurt reactions
	// ═══════════════════════════════════════════════════════════════════

	// Exhausted roll (no i-frames) — knockdown punishment
	if (bIsDodging)
	{
		InterruptActions();
		bIsHurt = true;
		bKnockdownFromHeavyOrAir = true;
		PlayHeavyHurt();
		return;
	}

	// Guard break
	if (bLastHitCausedGuardBreak)
	{
		bLastHitCausedGuardBreak = false;
		InterruptActions();
		PlayGuardBreak();
		return;
	}

	// Successful block
	if (bLastHitWasGuarded)
	{
		bLastHitWasGuarded = false;
		PlayGuardHitReaction(LastOriginalDamage);
		return;
	}

	// Regular hit
	InterruptActions();
	bIsHurt = true;

	if (bAirborne) { bKnockdownFromHeavyOrAir = true; PlayAirHurt(); }
	else if (bHeavyHit) { bKnockdownFromHeavyOrAir = true; PlayHeavyHurt(); }
	else { bKnockdownFromHeavyOrAir = false; PlayRumble(LightRumble); PlayDirectionalHurt(DamageCauser); }
}

void ASoulsLikeDemoCharacter::PlayDirectionalHurt(AActor* DamageCauser)
{
	// Hurt grunt with random pick and pitch
	if (HurtGruntSounds.Num() > 0)
	{
		USoundBase* S = HurtGruntSounds[FMath::RandRange(0, HurtGruntSounds.Num() - 1)];
		if (S) UGameplayStatics::PlaySoundAtLocation(this, S, GetActorLocation(),
			1.0f, FMath::RandRange(0.85f, 1.15f));
	}

	UAnimMontage* MontFront = bIsTwoHanded ? TH_HurtFrontMontage : HurtFrontMontage;
	UAnimMontage* MontBack = bIsTwoHanded ? TH_HurtBackMontage : HurtBackMontage;
	UAnimMontage* MontLeft = bIsTwoHanded ? TH_HurtLeftMontage : HurtLeftMontage;
	UAnimMontage* MontRight = bIsTwoHanded ? TH_HurtRightMontage : HurtRightMontage;

	UAnimMontage* Montage = MontFront;
	if (DamageCauser)
	{
		const FVector HitDir = (DamageCauser->GetActorLocation() - GetActorLocation()).GetSafeNormal();
		const float F = FVector::DotProduct(GetActorForwardVector(), HitDir);
		const float R = FVector::DotProduct(GetActorRightVector(), HitDir);
		if (FMath::Abs(F) >= FMath::Abs(R)) Montage = (F >= 0.f) ? MontFront : MontBack;
		else Montage = (R >= 0.f) ? MontRight : MontLeft;
	}

	if (Montage)
	{
		PlayAnimMontage(Montage);
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
		{
			FOnMontageEnded D; D.BindUObject(this, &ASoulsLikeDemoCharacter::OnHurtMontageEnded); AI->Montage_SetEndDelegate(D, Montage);
		}

		// Start hurt cancel timer — player can dodge out after this delay
		bCanCancelHurt = false;
		GetWorldTimerManager().SetTimer(HurtCancelTimerHandle, this,
			&ASoulsLikeDemoCharacter::OpenHurtCancelWindow, HurtCancelDelay, false);
	}
	else bIsHurt = false;
}

void ASoulsLikeDemoCharacter::OnHurtMontageEnded(UAnimMontage* M, bool bI)
{
	bIsHurt = false;
	bCanCancelHurt = false;
	GetWorldTimerManager().ClearTimer(HurtCancelTimerHandle);
}

void ASoulsLikeDemoCharacter::PlayHeavyHurt()
{
	bIsHurt = true;

	PlayRumble(HeavyRumble);

	// Heavy hurt sound
	if (HeavyHurtSound)
		UGameplayStatics::PlaySoundAtLocation(this, HeavyHurtSound, GetActorLocation(), StateSoundVolume);

	// Invulnerable while on the ground and getting up
	if (HealthComponent) HealthComponent->SetInvulnerable(true);

	// Can't move while knocked down
	GetCharacterMovement()->DisableMovement();

	// Camera shake on heavy hit
	if (HeavyHitCameraShake)
	{
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
			PC->ClientStartCameraShake(HeavyHitCameraShake);
	}

	// Spawn heavy blood (bigger effect) — use pelvis bone so it follows the body on knockdown
	if (HeavyBloodHitVFX)
	{
		const FVector BloodLoc = GetMesh()->GetSocketLocation(FName("pelvis"));
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), HeavyBloodHitVFX, BloodLoc, FRotator::ZeroRotator, FVector(BloodVFXScale * 1.5f));
	}

	UAnimMontage* HeavyMont = bIsTwoHanded ? TH_HurtHeavyMontage : HurtHeavyMontage;
	if (HeavyMont)
	{
		const float Duration = PlayAnimMontage(HeavyMont);
		if (Duration > 0.f)
		{
			// Timer-based: fires when knockdown animation finishes (no auto blend out needed)
			GetWorldTimerManager().SetTimer(KnockdownTimerHandle, this,
				&ASoulsLikeDemoCharacter::OnHeavyKnockdownFinished, Duration, false);
		}
	}
}

void ASoulsLikeDemoCharacter::OnHeavyKnockdownFinished()
{
	PlayGetupOrDie();
}

void ASoulsLikeDemoCharacter::PlayAirHurt()
{
	bIsHurt = true;
	bIsAirHurt = true;

	// Invulnerable while falling, landing, and getting up
	if (HealthComponent) HealthComponent->SetInvulnerable(true);

	// Disable movement so player can't steer while hurt-falling
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	GetCharacterMovement()->GravityScale = 1.f;
	GetCharacterMovement()->Velocity = FVector::ZeroVector;

	UAnimMontage* AirBegin = bIsTwoHanded ? TH_AirHurtBeginMontage : AirHurtBeginMontage;
	if (AirBegin)
	{
		PlayAnimMontage(AirBegin);
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
		{
			FOnMontageEnded D; D.BindUObject(this, &ASoulsLikeDemoCharacter::OnAirHurtBeginEnded); AI->Montage_SetEndDelegate(D, AirBegin);
		}
	}
}

void ASoulsLikeDemoCharacter::OnAirHurtBeginEnded(UAnimMontage* M, bool bI)
{
	if (bIsAirHurt)
	{
		UAnimMontage* AirLoop = bIsTwoHanded ? TH_AirHurtLoopMontage : AirHurtLoopMontage;
		if (AirLoop) PlayAnimMontage(AirLoop);
	}
}

void ASoulsLikeDemoCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);

	// Air attack landing — play the landing montage
	if (bIsAirAttacking)
	{
		// Stop the loop montage
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
		{
			UAnimMontage* LoopMont = bIsTwoHanded ? TH_AirAttackLoopMontage : AirAttackLoopMontage;
			if (LoopMont) AI->Montage_Stop(0.1f, LoopMont);
		}

		UAnimMontage* LandMont = bIsTwoHanded ? TH_AirAttackLandMontage : AirAttackLandMontage;
		if (LandMont)
		{
			const float Dur = PlayAnimMontage(LandMont);
			if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
			{
				FOnMontageEnded D; D.BindUObject(this, &ASoulsLikeDemoCharacter::OnAirAttackLandEnded); AI->Montage_SetEndDelegate(D, LandMont);
			}

			// Open dodge cancel window at ~65% through the landing recovery
			bDodgeCancelWindowOpen = false;
			const float CancelDelay = Dur * AirAttackLandCancelPercent;
			GetWorldTimerManager().SetTimer(DodgeCancelTimerHandle, this,
				&ASoulsLikeDemoCharacter::OpenDodgeCancelWindow, CancelDelay, false);
		}
		else
		{
			bIsAirAttacking = false;
			bIsAttacking = false;
			EndWeaponTrace();
		}
		return;
	}

	// Air hurt landing
	if (!bIsAirHurt) return;
	bIsAirHurt = false;

	if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
	{
		UAnimMontage* LoopMont = bIsTwoHanded ? TH_AirHurtLoopMontage : AirHurtLoopMontage;
		if (LoopMont) AI->Montage_Stop(0.1f, LoopMont);
	}

	UAnimMontage* EndMont = bIsTwoHanded ? TH_AirHurtEndMontage : AirHurtEndMontage;
	if (EndMont)
	{
		const float Duration = PlayAnimMontage(EndMont);
		if (Duration > 0.f)
		{
			// Timer-based: fires when landing animation finishes
			GetWorldTimerManager().SetTimer(AirHurtEndTimerHandle, this,
				&ASoulsLikeDemoCharacter::OnAirLandingFinished, Duration, false);
		}
	}
}

void ASoulsLikeDemoCharacter::OnAirLandingFinished()
{
	PlayGetupOrDie();
}

void ASoulsLikeDemoCharacter::PlayGetupOrDie()
{
	if (HealthComponent && HealthComponent->IsDead())
	{
		HandleDeath();
		UAnimMontage* DieMont = bIsTwoHanded ? TH_Die02Montage : Die02Montage;
		if (DieMont) PlayAnimMontage(DieMont);
	}
	else
	{
		// Player is getting up — no longer invulnerable, can be hit during getup
		bKnockdownFromHeavyOrAir = false;
		if (HealthComponent) HealthComponent->SetInvulnerable(false);
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		UAnimMontage* GetupMont = bIsTwoHanded ? TH_GetupMontage : GetupMontage;
		if (GetupMont)
		{
			PlayAnimMontage(GetupMont);
			if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
			{
				FOnMontageEnded D; D.BindUObject(this, &ASoulsLikeDemoCharacter::OnGetupEnded); AI->Montage_SetEndDelegate(D, GetupMont);
			}

			// Can dodge out of getup after a short delay (Elden Ring style)
			bCanCancelHurt = false;
			GetWorldTimerManager().SetTimer(HurtCancelTimerHandle, this,
				&ASoulsLikeDemoCharacter::OpenHurtCancelWindow, HurtCancelDelay, false);
		}
		else bIsHurt = false;
	}
}

void ASoulsLikeDemoCharacter::OnGetupEnded(UAnimMontage* M, bool bI)
{
	bIsHurt = false;
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}

void ASoulsLikeDemoCharacter::HandleDeath()
{
	bIsDead = true;
	bIsHurt = true;
	bIsAttacking = false;
	bIsGuarding = false;
	bIsDodging = false;
	bIsUsingPotion = false;
	bIsGuardBroken = false;
	bIsCharging = false;
	bIsLunging = false;
	bIsAirAttacking = false;

	// Stop everything
	GetCharacterMovement()->DisableMovement();
	GetCharacterMovement()->StopMovementImmediately();
	EndWeaponTrace();

	// Clear all timers
	GetWorldTimerManager().ClearTimer(PotionHealTimerHandle);
	GetWorldTimerManager().ClearTimer(HurtCancelTimerHandle);
	GetWorldTimerManager().ClearTimer(DodgeChainTimerHandle);
	GetWorldTimerManager().ClearTimer(HitstopTimerHandle);

	// Stop rotating toward lock-on target but keep camera locked on
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = false;

	// Restore time dilation in case hitstop was active
	CustomTimeDilation = 1.0f;

	// Death blood burst
	if (DeathBloodVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), DeathBloodVFX,
			GetMesh()->GetSocketLocation(FName("pelvis")), FRotator::ZeroRotator, FVector(BloodVFXScale * 2.f));
	}

	// Death sound
	if (DeathSound)
		UGameplayStatics::PlaySoundAtLocation(this, DeathSound, GetActorLocation(), StateSoundVolume);

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
		DisableInput(PC);
}

// == Hitstop ==================================================================

void ASoulsLikeDemoCharacter::ApplyHitstop(AActor* OtherActor)
{
	if (HitstopDuration <= 0.f) return;

	// Pause animations on both characters (NOT time dilation — that causes freezes)
	if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
		AI->Montage_Pause();

	HitstopOtherActor = OtherActor;
	if (ACharacter* OtherChar = Cast<ACharacter>(OtherActor))
		if (UAnimInstance* OtherAI = OtherChar->GetMesh()->GetAnimInstance())
			OtherAI->Montage_Pause();

	GetWorldTimerManager().SetTimer(HitstopTimerHandle, this,
		&ASoulsLikeDemoCharacter::EndHitstop, HitstopDuration, false);
}

void ASoulsLikeDemoCharacter::EndHitstop()
{
	// Resume animations
	if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
		AI->Montage_Resume(nullptr);

	if (HitstopOtherActor.IsValid())
		if (ACharacter* OtherChar = Cast<ACharacter>(HitstopOtherActor.Get()))
			if (UAnimInstance* OtherAI = OtherChar->GetMesh()->GetAnimInstance())
				OtherAI->Montage_Resume(nullptr);

	HitstopOtherActor = nullptr;
}

// == Health Potion ============================================================

void ASoulsLikeDemoCharacter::UsePotion()
{
	// Can't use potion if busy or dead
	if (bIsDead || bIsDodging || bIsAttacking || bIsHurt || bIsGuardBroken || bIsUsingPotion || bIsSwappingWeapon || bIsWalkingThroughFogWall) return;

	// Drop guard if guarding
	if (bIsGuarding)
	{
		bIsGuarding = false;
		if (StaminaComponent) StaminaComponent->SetRegenPaused(false);
	}

	// No potions left — play the empty flask animation
	if (CurrentPotions <= 0)
	{
		UAnimMontage* EmptyMont = bIsTwoHanded ? TH_PotionEmptyMontage : PotionEmptyMontage;
		if (EmptyMont)
		{
			bIsUsingPotion = true;
			GetCharacterMovement()->DisableMovement();
			PlayAnimMontage(EmptyMont);

			// Empty flask clink
			if (PotionEmptySound)
				UGameplayStatics::PlaySoundAtLocation(this, PotionEmptySound, GetActorLocation(), PotionSoundVolume);
			if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
			{
				FOnMontageEnded D;
				D.BindUObject(this, &ASoulsLikeDemoCharacter::OnPotionMontageEnded);
				AI->Montage_SetEndDelegate(D, EmptyMont);
			}
		}
		return;
	}

	UAnimMontage* DrinkMont = bIsTwoHanded ? TH_PotionMontage : PotionMontage;
	if (!DrinkMont) return;

	bIsUsingPotion = true;
	CurrentPotions--;
	GetCharacterMovement()->DisableMovement();

	// Potion drink gulp
	if (PotionDrinkSound)
		UGameplayStatics::PlaySoundAtLocation(this, PotionDrinkSound, GetActorLocation(), PotionSoundVolume);

	const float Duration = PlayAnimMontage(DrinkMont);
	if (Duration <= 0.f) { bIsUsingPotion = false; CurrentPotions++; return; }

	GetWorldTimerManager().SetTimer(PotionHealTimerHandle, this,
		&ASoulsLikeDemoCharacter::ApplyPotionHeal, PotionHealDelay, false);

	if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
	{
		FOnMontageEnded D;
		D.BindUObject(this, &ASoulsLikeDemoCharacter::OnPotionMontageEnded);
		AI->Montage_SetEndDelegate(D, DrinkMont);
	}
}

void ASoulsLikeDemoCharacter::ApplyPotionHeal()
{
	if (!HealthComponent || bIsDead) return;

	HealthComponent->Heal(PotionHealAmount);

	// Heal chime
	if (PotionHealSound)
		UGameplayStatics::PlaySoundAtLocation(this, PotionHealSound, GetActorLocation(), PotionSoundVolume);

	// Spawn heal VFX
	if (PotionHealVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), PotionHealVFX,
			GetActorLocation() + FVector(0, 0, 50), FRotator::ZeroRotator, FVector(PotionHealVFXScale));
	}
}

void ASoulsLikeDemoCharacter::OnPotionMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	bIsUsingPotion = false;
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);

	// If interrupted (got hit), cancel the heal if it hasn't happened yet
	if (bInterrupted)
	{
		GetWorldTimerManager().ClearTimer(PotionHealTimerHandle);
	}
}

// == Weapon Style Swap ========================================================

void ASoulsLikeDemoCharacter::SwapWeaponStyle()
{
	if (bIsDead || bIsDodging || bIsAttacking || bIsHurt || bIsGuardBroken || bIsUsingPotion || bIsSwappingWeapon || bIsWalkingThroughFogWall) return;

	if (bIsGuarding)
	{
		bIsGuarding = false;
		if (StaminaComponent) StaminaComponent->SetRegenPaused(false);
	}

	bIsSwappingWeapon = true;

	// Pick the transition animation (based on CURRENT state before toggle)
	UAnimMontage* SwapMontage = bIsTwoHanded ? SwapToSwordShieldMontage : SwapToTwoHandMontage;

	// SSH→2H: hide shield immediately when starting the swap
	if (!bIsTwoHanded && ShieldMeshRef)
	{
		ShieldMeshRef->SetVisibility(false);
	}

	// Toggle weapon style NOW so the blendspace matches when the montage ends
	bIsTwoHanded = !bIsTwoHanded;

	// Adjust sword position immediately
	if (SwordMeshRef)
	{
		if (bIsTwoHanded)
		{
			SwordMeshRef->SetRelativeLocation(SSH_SwordLocation + TH_SwordLocationOffset);
			SwordMeshRef->SetRelativeRotation(SSH_SwordRotation + TH_SwordRotationOffset);
		}
		else
		{
			SwordMeshRef->SetRelativeLocation(SSH_SwordLocation);
			SwordMeshRef->SetRelativeRotation(SSH_SwordRotation);
		}
	}

	if (SwapMontage)
	{
		PlayAnimMontage(SwapMontage);
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
		{
			FOnMontageEnded D;
			D.BindUObject(this, &ASoulsLikeDemoCharacter::OnSwapMontageEnded);
			AI->Montage_SetEndDelegate(D, SwapMontage);
		}
	}
	else
	{
		OnSwapMontageEnded(nullptr, false);
	}
}

void ASoulsLikeDemoCharacter::OnSwapMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	bIsSwappingWeapon = false;

	if (bInterrupted)
	{
		// If interrupted, revert back
		bIsTwoHanded = !bIsTwoHanded;
		if (ShieldMeshRef) ShieldMeshRef->SetVisibility(!bIsTwoHanded);
		if (SwordMeshRef)
		{
			if (bIsTwoHanded)
			{
				SwordMeshRef->SetRelativeLocation(SSH_SwordLocation + TH_SwordLocationOffset);
				SwordMeshRef->SetRelativeRotation(SSH_SwordRotation + TH_SwordRotationOffset);
			}
			else
			{
				SwordMeshRef->SetRelativeLocation(SSH_SwordLocation);
				SwordMeshRef->SetRelativeRotation(SSH_SwordRotation);
			}
		}
		return;
	}

	// 2H→SSH: show shield at the END of the transition (player pulls it out)
	if (!bIsTwoHanded && ShieldMeshRef)
	{
		ShieldMeshRef->SetVisibility(true);
	}
}

// == Heavy Attack (2H Charge) =================================================

void ASoulsLikeDemoCharacter::OnHeavyAttackPressed()
{
	if (!bIsTwoHanded) return; // 2H only
	if (bIsDead || bIsDodging || bIsAttacking || bIsHurt || bIsGuardBroken || bIsUsingPotion || bIsSwappingWeapon || bIsCharging || bIsLunging || bIsWalkingThroughFogWall) return;
	if (StaminaComponent && !StaminaComponent->ConsumeStamina(HeavyAttackStaminaCost)) return;

	if (bIsGuarding)
	{
		bIsGuarding = false;
		if (StaminaComponent) StaminaComponent->SetRegenPaused(false);
	}

	bIsAttacking = true;
	bIsCharging = true;
	ChargeStartTime = GetWorld()->GetTimeSeconds();

	// Face lock-on target
	if (LockOnComponent && LockOnComponent->IsLockedOn())
	{
		if (AActor* Target = LockOnComponent->GetCurrentTarget())
		{
			const FVector Dir = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
			SetActorRotation(FRotator(0.f, Dir.Rotation().Yaw, 0.f));
		}
	}

	if (ChargeBeginMontage)
	{
		const float Duration = PlayAnimMontage(ChargeBeginMontage);
		if (Duration > 0.f)
		{
			// Start loop slightly BEFORE begin ends to avoid idle pop
			const float OverlapTime = FMath::Max(Duration - 0.1f, 0.1f);
			FTimerHandle ChargeBeginTimer;
			GetWorldTimerManager().SetTimer(ChargeBeginTimer, [this]()
				{
					if (bIsCharging && ChargeLoopMontage)
					{
						PlayAnimMontage(ChargeLoopMontage);
					}
				}, OverlapTime, false);
		}
	}
	else if (ChargeLoopMontage)
	{
		PlayAnimMontage(ChargeLoopMontage);
	}
}

void ASoulsLikeDemoCharacter::OnChargeBeginEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (bInterrupted || !bIsCharging) return;

	// Transition to charge loop
	if (ChargeLoopMontage)
	{
		PlayAnimMontage(ChargeLoopMontage);
	}
}

void ASoulsLikeDemoCharacter::OnHeavyAttackReleased()
{
	if (!bIsCharging) return;
	StartChargeLunge();
}

void ASoulsLikeDemoCharacter::StartChargeLunge()
{
	if (!bIsCharging) return;

	// Calculate charge percent and damage
	const float ChargeTime = FMath::Clamp(GetWorld()->GetTimeSeconds() - ChargeStartTime, 0.f, MaxChargeTime);
	const float ChargePercent = ChargeTime / MaxChargeTime;
	CurrentHeavyDamage = HeavyAttackBaseDamage * (1.f + ChargePercent * (HeavyAttackMaxMultiplier - 1.f));

	bIsCharging = false;
	bIsLunging = true;

	// Face lock-on target before lunge
	if (LockOnComponent && LockOnComponent->IsLockedOn())
	{
		if (AActor* Target = LockOnComponent->GetCurrentTarget())
		{
			const FVector Dir = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
			SetActorRotation(FRotator(0.f, Dir.Rotation().Yaw, 0.f));
		}
	}

	// Stop the charge animation and play the lunge
	if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
		AI->Montage_Stop(0.05f);

	if (ChargeLungeMontage)
	{
		PlayAnimMontage(ChargeLungeMontage);
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
		{
			FOnMontageEnded D;
			D.BindUObject(this, &ASoulsLikeDemoCharacter::OnLungeMontageEnded);
			AI->Montage_SetEndDelegate(D, ChargeLungeMontage);
		}
	}
	else
	{
		bIsLunging = false;
		bIsAttacking = false;
	}
}

void ASoulsLikeDemoCharacter::OnLungeMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	bIsLunging = false;
	bIsAttacking = false;
	EndWeaponTrace();
}

// == Music ====================================================================

void ASoulsLikeDemoCharacter::StartBossMusic()
{
	if (bBossMusicPlaying || !BossFightMusic || !MusicComponent) return;
	bBossMusicPlaying = true;

	MusicComponent->Stop();
	MusicComponent->SetSound(BossFightMusic);
	MusicComponent->SetVolumeMultiplier(MusicVolume);
	MusicComponent->Play();
}

void ASoulsLikeDemoCharacter::StopBossMusic()
{
	if (!bBossMusicPlaying || !MusicComponent) return;
	bBossMusicPlaying = false;

	MusicComponent->Stop();
	if (DungeonMusic)
	{
		MusicComponent->SetSound(DungeonMusic);
		MusicComponent->SetVolumeMultiplier(MusicVolume);
		MusicComponent->Play();
	}
}

// == Air Attack ===============================================================

void ASoulsLikeDemoCharacter::PlayRumble(UForceFeedbackEffect* Effect)
{
	if (!Effect) return;
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		FForceFeedbackParameters Params;
		Params.bLooping = false;
		Params.bPlayWhilePaused = false;
		PC->ClientPlayForceFeedback(Effect, Params);
	}
}

void ASoulsLikeDemoCharacter::StartAirAttack()
{
	// Clean up any ground combo state
	if (bIsAttacking) { EndWeaponTrace(); }
	ResetCombo();
	if (UAnimInstance* AI = GetMesh()->GetAnimInstance()) AI->Montage_Stop(0.1f);

	bIsAirAttacking = true;
	bIsAttacking = true;

	// Check if the player is close to the ground — if so, skip begin/loop and go straight to land
	FHitResult GroundHit;
	const FVector TraceStart = GetActorLocation();
	const FVector TraceEnd = TraceStart - FVector(0.f, 0.f, 200.f);
	const bool bNearGround = GetWorld()->LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECC_Visibility);

	if (bNearGround && GroundHit.Distance < 150.f)
	{
		// Too close to the ground — skip straight to landing
		UAnimMontage* LandMont = bIsTwoHanded ? TH_AirAttackLandMontage : AirAttackLandMontage;
		if (LandMont)
		{
			const float Dur = PlayAnimMontage(LandMont);
			if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
			{
				FOnMontageEnded D; D.BindUObject(this, &ASoulsLikeDemoCharacter::OnAirAttackLandEnded); AI->Montage_SetEndDelegate(D, LandMont);
			}

			// Open dodge cancel window at ~65% through the landing recovery
			bDodgeCancelWindowOpen = false;
			const float CancelDelay = Dur * AirAttackLandCancelPercent;
			GetWorldTimerManager().SetTimer(DodgeCancelTimerHandle, this,
				&ASoulsLikeDemoCharacter::OpenDodgeCancelWindow, CancelDelay, false);
		}
		else { bIsAirAttacking = false; bIsAttacking = false; }
		return;
	}

	// Normal air attack — play begin, then loop, then land on Landed()
	// Sound is handled by the WeaponTraceNotifyState on the montage, not here
	UAnimMontage* BeginMont = bIsTwoHanded ? TH_AirAttackBeginMontage : AirAttackBeginMontage;
	if (BeginMont)
	{
		PlayAnimMontage(BeginMont);
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
		{
			FOnMontageEnded D; D.BindUObject(this, &ASoulsLikeDemoCharacter::OnAirAttackBeginEnded); AI->Montage_SetEndDelegate(D, BeginMont);
		}
	}
}

void ASoulsLikeDemoCharacter::OnAirAttackBeginEnded(UAnimMontage* M, bool bI)
{
	if (bIsDead || !bIsAirAttacking) return;

	// If already on the ground, skip the loop — Landed() will handle the landing montage
	if (GetCharacterMovement()->IsMovingOnGround()) return;

	// Transition to loop — stays here until the player lands
	UAnimMontage* LoopMont = bIsTwoHanded ? TH_AirAttackLoopMontage : AirAttackLoopMontage;
	if (LoopMont) PlayAnimMontage(LoopMont);
}

void ASoulsLikeDemoCharacter::OnAirAttackLandEnded(UAnimMontage* M, bool bI)
{
	bIsAirAttacking = false;
	bIsAttacking = false;
	ResetCombo();
	EndWeaponTrace();
}

// == Fog Wall Walk-Through ====================================================

void ASoulsLikeDemoCharacter::BeginFogWallWalkThrough(FVector Direction, float Speed)
{
	if (bIsDead || bIsWalkingThroughFogWall) return;

	bIsWalkingThroughFogWall = true;
	FogWallWalkDirection = Direction.GetSafeNormal();
	FogWallWalkSpeed = Speed;

	// Store current walk speed so we restore the exact value
	PreFogWallWalkSpeed = GetCharacterMovement()->MaxWalkSpeed;
	GetCharacterMovement()->MaxWalkSpeed = FogWallWalkSpeed;

	// Face the player toward the fog wall
	FRotator FaceDir = FogWallWalkDirection.Rotation();
	FaceDir.Pitch = 0.f;
	FaceDir.Roll = 0.f;
	SetActorRotation(FaceDir);

	// Interrupt any current actions
	if (bIsGuarding)
	{
		bIsGuarding = false;
		if (StaminaComponent) StaminaComponent->SetRegenPaused(false);
	}
	if (bIsAttacking) { bIsAttacking = false; ResetCombo(); }
	if (bIsDodging) { bIsDodging = false; }
	if (UAnimInstance* AI = GetMesh()->GetAnimInstance()) AI->Montage_Stop(0.2f);
}

void ASoulsLikeDemoCharacter::EndFogWallWalkThrough()
{
	if (!bIsWalkingThroughFogWall) return;

	bIsWalkingThroughFogWall = false;
	GetCharacterMovement()->MaxWalkSpeed = PreFogWallWalkSpeed;
}