#include "BossCharacter.h"
#include "HealthComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraComponent.h"
#include "Components/AudioComponent.h"
#include "SoulsLikeDemoCharacter.h"

ABossCharacter::ABossCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->bUseControllerDesiredRotation = false;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 360.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = 650.f;
	GetCharacterMovement()->MaxAcceleration = 3000.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 3000.f;
}

void ABossCharacter::BeginPlay()
{
	Super::BeginPlay();
	PlayerRef = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0);
	if (HealthComponent) HealthComponent->OnDeath.AddDynamic(this, &ABossCharacter::OnBossDeath);
	OnTakeAnyDamage.AddDynamic(this, &ABossCharacter::OnBossDamaged);
	SetState(EBossState::Inactive);
	SpawnLocation = GetActorLocation();
	SpawnRotation = GetActorRotation();
	CurrentIdleWait = FMath::RandRange(IdleMinTime, IdleMaxTime);

	// Start kneeling
	if (KneelMontage) PlayAnimMontage(KneelMontage);
}

bool ABossCharacter::IsPlayerDead() const
{
	if (!PlayerRef) return true;
	UHealthComponent* PlayerHealth = PlayerRef->FindComponentByClass<UHealthComponent>();
	return PlayerHealth && PlayerHealth->IsDead();
}

bool ABossCharacter::CanBeTargeted_Implementation() const
{
	return CurrentState != EBossState::Dead && CurrentState != EBossState::Inactive;
}

FVector ABossCharacter::GetLockOnLocation_Implementation() const
{
	return GetActorLocation() + FVector(0.f, 0.f, 80.f);
}

void ABossCharacter::SetState(EBossState NewState)
{
	const bool bMoving = (NewState == EBossState::Approach || NewState == EBossState::Chase || NewState == EBossState::Returning);
	GetCharacterMovement()->bOrientRotationToMovement = bMoving;

	// Stop residual velocity when entering a non-moving state
	if (!bMoving && NewState != EBossState::LeapWindup && NewState != EBossState::LeapAir)
	{
		GetCharacterMovement()->StopMovementImmediately();
	}

	// Reset speed ramp when entering a new movement state
	if (bMoving) CurrentMoveSpeed = 0.f;

	// Restore player collision if leaving a leap state
	if (CurrentState == EBossState::LeapWindup || CurrentState == EBossState::LeapAir)
	{
		if (NewState != EBossState::LeapWindup && NewState != EBossState::LeapAir && NewState != EBossState::LeapLand)
		{
			if (PlayerRef) GetCapsuleComponent()->IgnoreActorWhenMoving(PlayerRef, false);
		}
	}

	CurrentState = NewState;
	StateTimer = 0.f;
}

void ABossCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	StateTimer += DeltaTime;

	if (bIsBossTracing) PerformBossWeaponTrace();

	TimeSinceLastPoiseHit += DeltaTime;
	if (TimeSinceLastPoiseHit > PoiseRegenDelay && CurrentPoiseDamage > 0.f)
		CurrentPoiseDamage = FMath::Max(0.f, CurrentPoiseDamage - PoiseRegenRate * DeltaTime);

	switch (CurrentState)
	{
	case EBossState::Inactive:   TickInactive(DeltaTime);   break;
	case EBossState::Aggro:      TickAggro(DeltaTime);      break;
	case EBossState::Idle:       TickIdle(DeltaTime);       break;
	case EBossState::Approach:   TickApproach(DeltaTime);    break;
	case EBossState::Chase:      TickChase(DeltaTime);      break;
	case EBossState::MeleeCombo: TickMeleeCombo(DeltaTime);  break;
	case EBossState::GroundSlam: TickGroundSlam(DeltaTime);  break;
	case EBossState::LeapWindup: TickLeapWindup(DeltaTime);  break;
	case EBossState::LeapAir:    TickLeapAir(DeltaTime);    break;
	case EBossState::LeapLand:   TickLeapLand(DeltaTime);   break;
	case EBossState::Recovery:   TickRecovery(DeltaTime);   break;
	case EBossState::Flinch:     TickFlinch(DeltaTime);     break;
	case EBossState::Returning:  TickReturning(DeltaTime);  break;
	case EBossState::Dead:       break;
	}

	// Force-set the AnimBP GroundSpeed from C++ (bypasses AnimBP Event Graph issues)
	if (UAnimInstance* AnimInst = GetMesh()->GetAnimInstance())
	{
		const float Speed = GetVelocity().Size2D();

		// Try common variable names used in AnimBPs
		static const FName SpeedNames[] = { FName("GroundSpeed"), FName("Speed"), FName("MovementSpeed") };
		bool bSet = false;
		for (const FName& Name : SpeedNames)
		{
			FProperty* SpeedProp = AnimInst->GetClass()->FindPropertyByName(Name);
			if (SpeedProp)
			{
				float* SpeedPtr = SpeedProp->ContainerPtrToValuePtr<float>(AnimInst);
				if (SpeedPtr) { *SpeedPtr = Speed; bSet = true; break; }
			}
		}

		if (bShowDebug && !bSet)
		{
			GEngine->AddOnScreenDebugMessage(2, 0.f, FColor::Red,
				TEXT("WARNING: Could not find GroundSpeed/Speed variable on AnimBP!"));
		}
	}

	// If player dies, let boss finish current attack then walk back
	if (IsPlayerDead() && CurrentState != EBossState::Dead &&
		CurrentState != EBossState::Inactive && CurrentState != EBossState::Returning)
	{
		// Clean up charge VFX and weapon trace immediately
		GetWorldTimerManager().ClearTimer(ComboChainTimerHandle);
		GetWorldTimerManager().ClearTimer(GroundSlamChainTimer);
		GetWorldTimerManager().ClearTimer(GroundSlamDamageTimer);
		if (ActiveChargeVFX) { ActiveChargeVFX->DestroyComponent(); ActiveChargeVFX = nullptr; }
		EndBossWeaponTrace();

		// If boss is mid-attack (has a montage playing), let it finish naturally
		UAnimInstance* AI = GetMesh()->GetAnimInstance();
		if (AI && AI->IsAnyMontagePlaying())
		{
			// Flag that we should return after the current montage ends
			bPendingReturnAfterAttack = true;
		}
		else
		{
			// Not mid-attack — return immediately
			SetState(EBossState::Returning);
		}

		// Stop boss music when player dies
		if (PlayerRef)
		{
			ASoulsLikeDemoCharacter* PlayerChar = Cast<ASoulsLikeDemoCharacter>(PlayerRef);
			if (PlayerChar) PlayerChar->StopBossMusic();
		}
	}

	// If pending return and the montage has finished, transition now
	if (bPendingReturnAfterAttack && CurrentState != EBossState::Returning && CurrentState != EBossState::Dead)
	{
		UAnimInstance* AI = GetMesh()->GetAnimInstance();
		if (!AI || !AI->IsAnyMontagePlaying())
		{
			bPendingReturnAfterAttack = false;
			SetState(EBossState::Returning);
		}
	}

	if (bShowDebug)
	{
		const FString S = StaticEnum<EBossState>()->GetNameStringByValue(static_cast<int64>(CurrentState));
		GEngine->AddOnScreenDebugMessage(1, 0.f, FColor::Cyan,
			FString::Printf(TEXT("Boss: %s | HP: %.0f | Dist: %.0f | Speed: %.0f | Combo: %d/%d | Attacks: %d"),
				*S, HealthComponent ? HealthComponent->CurrentHealth : 0.f,
				GetDistToPlayer(), GetVelocity().Size2D(), CurrentComboHit, TargetComboLength, ConsecutiveAttackCount));
	}
}

// == Helpers ==================================================================

float ABossCharacter::GetDistToPlayer() const
{
	return PlayerRef ? FVector::Dist(GetActorLocation(), PlayerRef->GetActorLocation()) : 99999.f;
}

void ABossCharacter::FacePlayer(float DeltaTime)
{
	if (!PlayerRef) return;
	const FVector Dir = (PlayerRef->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	const FRotator Smoothed = FMath::RInterpTo(GetActorRotation(), Dir.Rotation(), DeltaTime, FacePlayerSpeed);
	SetActorRotation(FRotator(0.f, Smoothed.Yaw, 0.f));
}

void ABossCharacter::SnapFacePlayer()
{
	if (!PlayerRef) return;
	const FVector Dir = (PlayerRef->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	SetActorRotation(FRotator(0.f, Dir.Rotation().Yaw, 0.f));
}

void ABossCharacter::MoveTowardPlayer(float Speed)
{
	if (!PlayerRef) return;
	GetCharacterMovement()->MaxWalkSpeed = Speed;
	const FVector Dir = (PlayerRef->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	AddMovementInput(Dir, 1.f);
}

// == State Ticks ==============================================================

void ABossCharacter::TickInactive(float DeltaTime)
{
	// Don't aggro if the player is dead
	if (IsPlayerDead()) return;

	if (GetDistToPlayer() < AggroRange)
	{
		// Stop the kneel montage so the blendspace can take over
		if (KneelMontage)
		{
			if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
				AI->Montage_Stop(0.3f, KneelMontage);
		}

		if (AggroMontage)
		{
			SetState(EBossState::Aggro);
			PlayAnimMontage(AggroMontage);

			// Boss aggro roar
			if (BossAggroSound)
				UGameplayStatics::PlaySoundAtLocation(this, BossAggroSound, GetActorLocation(), BossStateVolume);
		}
		else
		{
			SetState(EBossState::Idle);
		}

		// Encounter voice line — plays once ("You're walking into your doom!")
		if (BossEncounterVoice && !bEncounterVoicePlayed)
		{
			bEncounterVoicePlayed = true;
			EncounterVoicePlayedTime = GetWorld()->GetTimeSeconds();
			UGameplayStatics::PlaySoundAtLocation(this, BossEncounterVoice, GetActorLocation(), BossVoiceVolume);
		}

		// Start boss music via the player
		if (PlayerRef)
		{
			ASoulsLikeDemoCharacter* PlayerChar = Cast<ASoulsLikeDemoCharacter>(PlayerRef);
			if (PlayerChar) PlayerChar->StartBossMusic();
		}
	}
}

void ABossCharacter::TickAggro(float DeltaTime)
{
	UAnimInstance* AI = GetMesh()->GetAnimInstance();
	if (!AI || !AggroMontage || !AI->Montage_IsPlaying(AggroMontage))
		SetState(EBossState::Idle);
}

void ABossCharacter::TickIdle(float DeltaTime)
{
	FacePlayer(DeltaTime);

	// Random threat voice line with cooldown
	if (BossThreatVoices.Num() > 0 && StateTimer > 0.5f)
	{
		// Don't play threat voices until EncounterVoiceBlockDuration after the encounter voice
		const float TimeSinceEncounter = GetWorld()->GetTimeSeconds() - EncounterVoicePlayedTime;
		if (TimeSinceEncounter >= EncounterVoiceBlockDuration)
		{
			const float TimeSinceLastVoice = GetWorld()->GetTimeSeconds() - LastThreatVoiceTime;
			if (TimeSinceLastVoice >= ThreatVoiceCooldown && FMath::FRand() < ThreatVoiceChance * DeltaTime)
			{
				USoundBase* Voice = BossThreatVoices[FMath::RandRange(0, BossThreatVoices.Num() - 1)];
				if (Voice)
				{
					UGameplayStatics::PlaySoundAtLocation(this, Voice, GetActorLocation(),
						BossVoiceVolume, FMath::RandRange(0.95f, 1.05f));
					LastThreatVoiceTime = GetWorld()->GetTimeSeconds();
				}
			}
		}
	}

	if (StateTimer >= CurrentIdleWait)
		ChooseNextAction();
}

void ABossCharacter::TickApproach(float DeltaTime)
{
	const float Dist = GetDistToPlayer();
	MoveTowardPlayer(WalkSpeed);
	if (Dist <= MeleeRange) { StartMeleeCombo(); return; }
	if (StateTimer > ApproachToChaseTime) SetState(EBossState::Chase);
}

void ABossCharacter::TickChase(float DeltaTime)
{
	const float Dist = GetDistToPlayer();

	// Accelerate from walk to run over 2 seconds (like a car)
	const float AccelTime = 2.0f;
	const float SpeedAlpha = FMath::Clamp(StateTimer / AccelTime, 0.f, 1.f);
	const float CurrentSpeed = FMath::Lerp(WalkSpeed, RunSpeed, SpeedAlpha);
	MoveTowardPlayer(CurrentSpeed);

	if (Dist <= MeleeRange) { StartMeleeCombo(); return; }
	if (Dist > LeapSlamMinRange && StateTimer > 1.0f && FMath::FRand() < LeapSlamChance * DeltaTime * 2.f)
		StartLeapSlam();
}

void ABossCharacter::TickMeleeCombo(float DeltaTime)
{
	FacePlayer(DeltaTime);
}

void ABossCharacter::TickGroundSlam(float DeltaTime)
{
	FacePlayer(DeltaTime);
}

void ABossCharacter::TickLeapWindup(float DeltaTime) {}
void ABossCharacter::TickLeapLand(float DeltaTime) {}

void ABossCharacter::TickLeapAir(float DeltaTime)
{
	if (GetCharacterMovement()->IsMovingOnGround())
	{
		// Re-enable collision with player now that we've landed
		if (PlayerRef) GetCapsuleComponent()->IgnoreActorWhenMoving(PlayerRef, false);

		if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
			if (LeapFallLoopMontage) AI->Montage_Stop(0.05f, LeapFallLoopMontage);
		SetState(EBossState::LeapLand);
		if (LeapLandMontage)
		{
			PlayAnimMontage(LeapLandMontage);
			if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
			{
				FOnMontageEnded D; D.BindUObject(this, &ABossCharacter::OnLeapLandEnded); AI->Montage_SetEndDelegate(D, LeapLandMontage);
			}
		}
		ApplyLeapSlamDamage();
	}
}

void ABossCharacter::TickRecovery(float DeltaTime)
{
	FacePlayer(DeltaTime);
	if (StateTimer >= RecoveryTime)
	{
		if (ConsecutiveAttackCount >= MaxConsecutiveAttacks)
		{
			ConsecutiveAttackCount = 0;
			CurrentIdleWait = FMath::RandRange(BreatherMinTime, BreatherMaxTime);
			SetState(EBossState::Idle);
		}
		else if (GetDistToPlayer() <= MeleeRange && FMath::FRand() < ReattackChance)
		{
			StartMeleeCombo();
		}
		else
		{
			ChooseNextAction();
		}
	}
}

void ABossCharacter::TickFlinch(float DeltaTime)
{
	UAnimInstance* AI = GetMesh()->GetAnimInstance();
	if (!AI || !FlinchMontage || !AI->Montage_IsPlaying(FlinchMontage))
		SetState(EBossState::Recovery);
}

void ABossCharacter::TickReturning(float DeltaTime)
{
	const float DistToSpawn = FVector::Dist(GetActorLocation(), SpawnLocation);
	if (DistToSpawn > 100.f)
	{
		GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
		const FVector Dir = (SpawnLocation - GetActorLocation()).GetSafeNormal2D();
		AddMovementInput(Dir, 1.f);
	}
	else
	{
		// Arrived — stop moving, face original direction, kneel
		GetCharacterMovement()->StopMovementImmediately();
		SetActorRotation(SpawnRotation);
		SetState(EBossState::Inactive);
		if (KneelMontage) PlayAnimMontage(KneelMontage);
	}
}

// == Decision Making ==========================================================

void ABossCharacter::ChooseNextAction()
{
	const float Dist = GetDistToPlayer();

	// Close: attack
	if (Dist <= MeleeRange)
	{
		StartMeleeCombo();
		return;
	}

	// Mid: ground slam or close distance
	if (Dist <= GroundSlamRange)
	{
		if (FMath::FRand() < GroundSlamChance) { StartGroundSlam(); return; }
		SetState(EBossState::Approach);
		return;
	}

	// Far: leap slam or chase
	if (Dist > LeapSlamMinRange && FMath::FRand() < LeapSlamChance)
	{
		StartLeapSlam();
		return;
	}

	// Default: chase
	SetState(EBossState::Chase);
	CurrentIdleWait = FMath::RandRange(IdleMinTime, IdleMaxTime);
}

// == Melee Combo (individual attacks, chained by timer) =======================

void ABossCharacter::StartMeleeCombo()
{
	CurrentComboHit = 0;
	TargetComboLength = FMath::RandRange(MinComboLength, MaxComboLength);

	// If the combo would end on Attack 3 (index 2), extend to 4 since 3+4 are paired
	if (TargetComboLength == 3)
	{
		TargetComboLength = 4;
	}

	ConsecutiveAttackCount++;
	SetState(EBossState::MeleeCombo);
	SnapFacePlayer();
	PlayNextComboHit();
}

void ABossCharacter::PlayNextComboHit()
{
	UAnimMontage* Montage = GetAttackMontage(CurrentComboHit);
	if (!Montage) { SetState(EBossState::Recovery); return; }

	// Attack 3 and 4 (index 2, 3) use heavy damage
	CurrentAttackDamage = (CurrentComboHit >= 2) ? HeavyMeleeDamage : MeleeDamage;

	// Blend out of the previous hit
	if (CurrentComboHit > 0)
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
			AI->Montage_Stop(ComboBlendTime);

	SnapFacePlayer();
	const float Duration = PlayAnimMontage(Montage);

	if (Duration <= 0.f) { SetState(EBossState::Recovery); return; }

	// More hits to chain? Use timer to chain early
	if (CurrentComboHit < TargetComboLength - 1)
	{
		GetWorldTimerManager().SetTimer(ComboChainTimerHandle, this,
			&ABossCharacter::OnComboChainTimer, Duration * ComboChainPercent, false);
	}
	else
	{
		// Last hit: wait for montage to finish, then recovery
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
		{
			FOnMontageEnded D; D.BindUObject(this, &ABossCharacter::OnLastComboHitEnded); AI->Montage_SetEndDelegate(D, Montage);
		}
	}
}

UAnimMontage* ABossCharacter::GetAttackMontage(int32 Index) const
{
	switch (Index)
	{
	case 0: return Attack1Montage;
	case 1: return Attack2Montage;
	case 2: return Attack3Montage;
	case 3: return Attack4Montage;
	default: return nullptr;
	}
}

void ABossCharacter::OnComboChainTimer()
{
	if (CurrentState != EBossState::MeleeCombo) return;
	CurrentComboHit++;

	// Attack 3 (index 2) ALWAYS chains into Attack 4 (index 3) regardless of distance or combo length
	if (CurrentComboHit == 3)
	{
		// Force Attack 4
		PlayNextComboHit();
		return;
	}

	// For other hits, check if player dodged away
	if (GetDistToPlayer() > MeleeRange * 2.5f)
	{
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance()) AI->Montage_Stop(ComboBlendTime);
		SetState(EBossState::Recovery);
		return;
	}

	PlayNextComboHit();
}

void ABossCharacter::OnLastComboHitEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (CurrentState != EBossState::MeleeCombo) return;
	SetState(EBossState::Recovery);
}

// == Ground Slam ==============================================================

void ABossCharacter::StartGroundSlam()
{
	ConsecutiveAttackCount++;
	SetState(EBossState::GroundSlam);
	SnapFacePlayer();

	// Attach charge-up VFX to the weapon
	if (GroundSlamChargeVFX)
	{
		ActiveChargeVFX = UNiagaraFunctionLibrary::SpawnSystemAttached(
			GroundSlamChargeVFX, GetMesh(), WeaponVFXSocket,
			FVector::ZeroVector, FRotator::ZeroRotator,
			EAttachLocation::SnapToTarget, true, true);
	}

	if (GroundSlamWindupMontage)
	{
		const float Duration = PlayAnimMontage(GroundSlamWindupMontage);
		if (Duration > 0.f)
			GetWorldTimerManager().SetTimer(GroundSlamChainTimer, this,
				&ABossCharacter::OnWindupFinished, Duration, false);
	}
	else OnWindupFinished();
}

void ABossCharacter::OnWindupFinished()
{
	if (CurrentState != EBossState::GroundSlam) return;
	SnapFacePlayer();

	// Stop the windup so impact plays immediately with no gap
	if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
		AI->Montage_Stop(0.0f);

	if (GroundSlamImpactMontage)
	{
		PlayAnimMontage(GroundSlamImpactMontage);
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
		{
			FOnMontageEnded D; D.BindUObject(this, &ABossCharacter::OnGroundSlamImpactEnded); AI->Montage_SetEndDelegate(D, GroundSlamImpactMontage);
		}

		// Delay the AOE damage until the hammer actually hits the ground
		GetWorldTimerManager().SetTimer(GroundSlamDamageTimer, this,
			&ABossCharacter::ApplyGroundSlamDamage, GroundSlamImpactDelay, false);
	}
}

void ABossCharacter::OnGroundSlamImpactEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (CurrentState != EBossState::GroundSlam) return;
	SetState(EBossState::Recovery);
}

void ABossCharacter::ApplyGroundSlamDamage()
{
	if (!PlayerRef) return;

	// Destroy the charge-up VFX on the weapon
	if (ActiveChargeVFX)
	{
		ActiveChargeVFX->DestroyComponent();
		ActiveChargeVFX = nullptr;
	}

	// Ground position for VFX
	const float GroundZ = GetActorLocation().Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + SlamVFXZOffset;
	const FVector GroundPos = FVector(GetActorLocation().X, GetActorLocation().Y, GroundZ);

	if (GroundSlamExplodeVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), GroundSlamExplodeVFX,
			GroundPos, FRotator::ZeroRotator, FVector(SlamVFXScale));
	}

	// Damage
	if (FVector::Dist(GetActorLocation(), PlayerRef->GetActorLocation()) <= GroundSlamAOERadius)
	{
		UGameplayStatics::ApplyDamage(PlayerRef, GroundSlamDamage, GetController(), this, nullptr);
	}

	// Camera shake for everyone nearby (even if they dodged)
	if (BossSlamShake)
	{
		if (APlayerController* PC = Cast<APlayerController>(UGameplayStatics::GetPlayerController(GetWorld(), 0)))
			PC->ClientStartCameraShake(BossSlamShake);
	}

	// Slam shockwave VFX — auto-scaled to match AOE radius
	if (GroundSlamVFX)
	{
		const float AOEScale = (SlamVFXBaseRadius > 0.f) ? GroundSlamAOERadius / SlamVFXBaseRadius : SlamVFXScale;
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), GroundSlamVFX,
			GroundPos, FRotator::ZeroRotator, FVector(AOEScale));
	}

	// Ground slam boom
	if (GroundSlamSound)
		UGameplayStatics::PlaySoundAtLocation(this, GroundSlamSound, GetActorLocation(), BossSlamVolume);

	if (bShowDebug)
		DrawDebugSphere(GetWorld(), GetActorLocation(), GroundSlamAOERadius, 16, FColor::Red, false, 1.0f);
}

// == Leap Slam ================================================================

void ABossCharacter::StartLeapSlam()
{
	ConsecutiveAttackCount++;
	SetState(EBossState::LeapWindup);
	SnapFacePlayer();

	// Leap slam roar
	if (BossLeapVoice)
		UGameplayStatics::PlaySoundAtLocation(this, BossLeapVoice, GetActorLocation(),
			BossVoiceVolume, FMath::RandRange(0.9f, 1.1f));

	// Ignore collision with player during the leap (boss passes through, doesn't bounce)
	if (PlayerRef) GetCapsuleComponent()->IgnoreActorWhenMoving(PlayerRef, true);

	// Leap roar/grunt
	if (BossLeapVoice)
		UGameplayStatics::PlaySoundAtLocation(this, BossLeapVoice, GetActorLocation(), BossVoiceVolume);

	if (LeapJumpMontage)
	{
		PlayAnimMontage(LeapJumpMontage);
		if (UAnimInstance* AI = GetMesh()->GetAnimInstance())
		{
			FOnMontageEnded D; D.BindUObject(this, &ABossCharacter::OnLeapJumpEnded); AI->Montage_SetEndDelegate(D, LeapJumpMontage);
		}
	}

	if (PlayerRef)
	{
		const FVector ToPlayer = PlayerRef->GetActorLocation() - GetActorLocation();
		const float Dist = ToPlayer.Size2D();
		const float ScaledForward = FMath::Clamp(Dist * 0.9f, LeapForwardForce * 0.5f, LeapForwardForce * 1.2f);
		LaunchCharacter(ToPlayer.GetSafeNormal2D() * ScaledForward + FVector(0.f, 0.f, LeapUpForce), true, true);
	}
}

void ABossCharacter::OnLeapJumpEnded(UAnimMontage* Montage, bool bInterrupted)
{
	SetState(EBossState::LeapAir);
	if (LeapFallLoopMontage) PlayAnimMontage(LeapFallLoopMontage);
}

void ABossCharacter::OnLeapLandEnded(UAnimMontage* Montage, bool bInterrupted)
{
	SetState(EBossState::Recovery);
}

void ABossCharacter::ApplyLeapSlamDamage()
{
	if (!PlayerRef) return;

	if (FVector::Dist(GetActorLocation(), PlayerRef->GetActorLocation()) <= LeapSlamRadius)
		UGameplayStatics::ApplyDamage(PlayerRef, LeapSlamDamage, GetController(), this, nullptr);

	// Use the player's feet as floor reference (player is always on the ground)
	ACharacter* PlayerChar = Cast<ACharacter>(PlayerRef);
	float FloorZ = GetActorLocation().Z - GetCapsuleComponent()->GetScaledCapsuleHalfHeight(); // fallback
	if (PlayerChar)
	{
		FloorZ = PlayerChar->GetActorLocation().Z - PlayerChar->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}
	const FVector GroundPos = FVector(GetActorLocation().X, GetActorLocation().Y, FloorZ + LeapSlamVFXZOffset);

	// Camera shake on leap slam landing
	if (BossSlamShake)
	{
		if (APlayerController* PC = Cast<APlayerController>(UGameplayStatics::GetPlayerController(GetWorld(), 0)))
			PC->ClientStartCameraShake(BossSlamShake);
	}

	// Leap slam VFX — auto-scaled to match leap slam radius
	if (LeapSlamVFX)
	{
		const float LeapScale = (SlamVFXBaseRadius > 0.f) ? LeapSlamRadius / SlamVFXBaseRadius : SlamVFXScale;
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), LeapSlamVFX,
			GroundPos, FRotator::ZeroRotator, FVector(LeapScale));
	}

	// Leap slam crash
	if (LeapSlamSound)
		UGameplayStatics::PlaySoundAtLocation(this, LeapSlamSound, GetActorLocation(), BossSlamVolume);

	if (bShowDebug)
		DrawDebugSphere(GetWorld(), GetActorLocation(), LeapSlamRadius, 16, FColor::Orange, false, 1.0f);
}

// == Boss Weapon Trace ========================================================

void ABossCharacter::StartBossWeaponTrace(FName StartSocket, FName EndSocket)
{
	bIsBossTracing = true;
	BossTraceStart = StartSocket;
	BossTraceEnd = EndSocket;
	BossHitActors.Empty();
	bHasHitEnvironmentThisSwing = false;

	// Boss weapon swing whoosh
	if (BossSwingSounds.Num() > 0)
	{
		USoundBase* S = BossSwingSounds[FMath::RandRange(0, BossSwingSounds.Num() - 1)];
		if (S) UGameplayStatics::PlaySoundAtLocation(this, S, GetActorLocation(),
			BossAttackVolume, FMath::RandRange(0.85f, 1.15f));
	}
}

void ABossCharacter::EndBossWeaponTrace()
{
	bIsBossTracing = false;
	BossHitActors.Empty();
}

void ABossCharacter::PerformBossWeaponTrace()
{
	USkeletalMeshComponent* BossMesh = GetMesh();
	if (!BossMesh) return;

	const FVector Start = BossMesh->GetSocketLocation(BossTraceStart);
	const FVector End = BossMesh->GetSocketLocation(BossTraceEnd);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	TArray<FHitResult> Hits;
	const bool bHit = GetWorld()->SweepMultiByChannel(
		Hits, Start, End, FQuat::Identity, ECC_Pawn,
		FCollisionShape::MakeSphere(BossTraceRadius), Params);

	if (bShowBossTraceDebug)
	{
		const FColor C = bHit ? FColor::Red : FColor::Green;
		DrawDebugLine(GetWorld(), Start, End, C, false, 0.1f, 0, 3.f);
		DrawDebugSphere(GetWorld(), Start, BossTraceRadius, 8, C, false, 0.1f);
		DrawDebugSphere(GetWorld(), End, BossTraceRadius, 8, C, false, 0.1f);
	}

	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (!HitActor || BossHitActors.Contains(HitActor)) continue;
		BossHitActors.Add(HitActor);

		UGameplayStatics::ApplyDamage(HitActor, CurrentAttackDamage, GetController(), this, nullptr);

		// Only spawn blood on targets WITH a health component and not invulnerable
		if (BossBloodVFX)
		{
			UHealthComponent* TargetHealth = HitActor->FindComponentByClass<UHealthComponent>();
			if (TargetHealth && !TargetHealth->IsInvulnerable())
			{
				const FRotator BloodDir = (Hit.ImpactPoint - GetActorLocation()).Rotation();
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), BossBloodVFX,
					Hit.ImpactPoint, BloodDir, FVector(BossVFXScale));

				// Boss hit impact sound
				if (BossHitImpactSounds.Num() > 0)
				{
					USoundBase* S = BossHitImpactSounds[FMath::RandRange(0, BossHitImpactSounds.Num() - 1)];
					if (S) UGameplayStatics::PlaySoundAtLocation(this, S, Hit.ImpactPoint,
						BossAttackVolume, FMath::RandRange(0.9f, 1.1f));
				}
			}
		}

		if (bShowBossTraceDebug)
			DrawDebugSphere(GetWorld(), Hit.ImpactPoint, 15.f, 8, FColor::Yellow, false, 1.0f);

		// Camera shake on heavy attacks — only if player is actually vulnerable
		if (CurrentAttackDamage >= 30.f && BossHeavyHitShake)
		{
			UHealthComponent* ShakeCheck = HitActor->FindComponentByClass<UHealthComponent>();
			if (!ShakeCheck || !ShakeCheck->IsInvulnerable())
			{
				if (APlayerController* PC = Cast<APlayerController>(UGameplayStatics::GetPlayerController(GetWorld(), 0)))
					PC->ClientStartCameraShake(BossHeavyHitShake);
			}
		}
	}

	// Close-range fallback: if the player is right in the boss's face and wasn't hit by trace
	if (PlayerRef && !BossHitActors.Contains(PlayerRef))
	{
		const float DistToPlayer = FVector::Dist(GetActorLocation(), PlayerRef->GetActorLocation());
		if (DistToPlayer < BossTraceRadius * 3.f)
		{
			BossHitActors.Add(PlayerRef);
			UGameplayStatics::ApplyDamage(PlayerRef, CurrentAttackDamage, GetController(), this, nullptr);

			if (BossBloodVFX)
			{
				UHealthComponent* TargetHealth = PlayerRef->FindComponentByClass<UHealthComponent>();
				if (!TargetHealth || !TargetHealth->IsInvulnerable())
				{
					const FVector BloodPos = PlayerRef->GetActorLocation() + FVector(0, 0, 60);
					const FRotator BloodDir = (BloodPos - GetActorLocation()).Rotation();
					UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), BossBloodVFX,
						BloodPos, BloodDir, FVector(BossVFXScale));
				}
			}
		}
	}

	// ── Environment impact — weapon hitting the ground/walls ─────────────
	if (!bHasHitEnvironmentThisSwing && BossWeaponImpactSounds.Num() > 0)
	{
		FCollisionQueryParams EnvParams;
		EnvParams.AddIgnoredActor(this);
		if (PlayerRef) EnvParams.AddIgnoredActor(PlayerRef);

		TArray<FHitResult> EnvHits;
		const bool bEnvHit = GetWorld()->SweepMultiByChannel(
			EnvHits, Start, End, FQuat::Identity, ECC_WorldStatic,
			FCollisionShape::MakeSphere(BossTraceRadius), EnvParams);

		if (bEnvHit)
		{
			bHasHitEnvironmentThisSwing = true;
			USoundBase* S = BossWeaponImpactSounds[FMath::RandRange(0, BossWeaponImpactSounds.Num() - 1)];
			if (S)
			{
				UGameplayStatics::PlaySoundAtLocation(this, S, EnvHits[0].ImpactPoint,
					BossWeaponImpactVolume, FMath::RandRange(0.9f, 1.1f));
			}
		}
	}
}

// == Boss Hitstop =============================================================

void ABossCharacter::ApplyBossHitstop(AActor* OtherActor)
{
	if (BossHitstopDuration <= 0.f) return;

	CustomTimeDilation = 0.01f;
	BossHitstopOtherActor = OtherActor;
	if (OtherActor) OtherActor->CustomTimeDilation = 0.01f;

	GetWorldTimerManager().SetTimer(BossHitstopTimerHandle, this,
		&ABossCharacter::EndBossHitstop, BossHitstopDuration, false);
}

void ABossCharacter::EndBossHitstop()
{
	CustomTimeDilation = 1.0f;
	if (BossHitstopOtherActor.IsValid()) BossHitstopOtherActor->CustomTimeDilation = 1.0f;
	BossHitstopOtherActor = nullptr;
}

// == Poise ====================================================================

void ABossCharacter::OnBossDamaged(AActor* DamagedActor, float Damage,
	const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	if (CurrentState == EBossState::Dead || CurrentState == EBossState::Inactive) return;

	CurrentPoiseDamage += Damage;
	TimeSinceLastPoiseHit = 0.f;

	if (CurrentPoiseDamage >= PoiseThreshold)
	{
		CurrentPoiseDamage = 0.f;
		if (CurrentState != EBossState::LeapWindup && CurrentState != EBossState::LeapAir &&
			CurrentState != EBossState::LeapLand && CurrentState != EBossState::Flinch &&
			CurrentState != EBossState::Dead)
		{
			GetWorldTimerManager().ClearTimer(ComboChainTimerHandle);
			GetWorldTimerManager().ClearTimer(GroundSlamChainTimer);
			GetWorldTimerManager().ClearTimer(GroundSlamDamageTimer);
			if (ActiveChargeVFX) { ActiveChargeVFX->DestroyComponent(); ActiveChargeVFX = nullptr; }
			EndBossWeaponTrace();
			if (UAnimInstance* AI = GetMesh()->GetAnimInstance()) AI->Montage_Stop(0.1f);
			SetState(EBossState::Flinch);
			if (FlinchMontage) PlayAnimMontage(FlinchMontage);

			// Boss flinch grunt
			if (BossFlinchSound)
				UGameplayStatics::PlaySoundAtLocation(this, BossFlinchSound, GetActorLocation(), BossStateVolume);

			// Big blood burst on poise break — at chest height
			if (BossFlinchBloodVFX)
			{
				const float ChestZ = GetActorLocation().Z; // capsule centre is roughly chest
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), BossFlinchBloodVFX,
					FVector(GetActorLocation().X, GetActorLocation().Y, ChestZ),
					FRotator::ZeroRotator, FVector(BossVFXScale * 2.f));
			}
		}
	}
}

// == Death ====================================================================

void ABossCharacter::OnBossDeath(AActor* Killer)
{
	if (CurrentState == EBossState::Dead) return;
	GetWorldTimerManager().ClearTimer(ComboChainTimerHandle);
	GetWorldTimerManager().ClearTimer(GroundSlamChainTimer);
	GetWorldTimerManager().ClearTimer(GroundSlamDamageTimer);
	if (ActiveChargeVFX) { ActiveChargeVFX->DestroyComponent(); ActiveChargeVFX = nullptr; }
	EndBossWeaponTrace();
	if (UAnimInstance* AI = GetMesh()->GetAnimInstance()) AI->Montage_Stop(0.1f);
	SetState(EBossState::Dead);
	GetCharacterMovement()->DisableMovement();

	// Death blood burst
	if (BossDeathBloodVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), BossDeathBloodVFX,
			GetActorLocation(), FRotator::ZeroRotator, FVector(BossVFXScale * 2.5f));
	}

	// Boss death sound
	if (BossDeathSound)
		UGameplayStatics::PlaySoundAtLocation(this, BossDeathSound, GetActorLocation(), BossStateVolume);

	// Stop boss music, return to dungeon music
	if (PlayerRef)
	{
		ASoulsLikeDemoCharacter* PlayerChar = Cast<ASoulsLikeDemoCharacter>(PlayerRef);
		if (PlayerChar) PlayerChar->StopBossMusic();
	}

	if (DeathMontage) PlayAnimMontage(DeathMontage);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}