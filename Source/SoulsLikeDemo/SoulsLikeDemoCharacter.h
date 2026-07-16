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
class UAudioComponent;
class UHealthComponent;
class UStaminaComponent;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

UCLASS(abstract)
class ASoulsLikeDemoCharacter : public ACharacter
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	ULockOnComponent* LockOnComponent;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UHealthComponent* HealthComponent;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UStaminaComponent* StaminaComponent;

protected:
	// -- Input Actions ----------------------------------------------------
	UPROPERTY(EditAnywhere, Category = "Input") UInputAction* JumpAction;
	UPROPERTY(EditAnywhere, Category = "Input") UInputAction* MoveAction;
	UPROPERTY(EditAnywhere, Category = "Input") UInputAction* LookAction;
	UPROPERTY(EditAnywhere, Category = "Input") UInputAction* MouseLookAction;
	UPROPERTY(EditAnywhere, Category = "Input") UInputAction* DodgeAction;
	UPROPERTY(EditAnywhere, Category = "Input") UInputAction* LockOnAction;
	UPROPERTY(EditAnywhere, Category = "Input") UInputAction* AttackAction;
	UPROPERTY(EditAnywhere, Category = "Input") UInputAction* GuardAction;
	UPROPERTY(EditAnywhere, Category = "Input") UInputAction* PotionAction;
	UPROPERTY(EditAnywhere, Category = "Input") UInputAction* SwapWeaponAction;
	UPROPERTY(EditAnywhere, Category = "Input") UInputAction* HeavyAttackAction;

	// -- Dodge -----------------------------------------------------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge") UAnimMontage* DodgeForwardMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge") UAnimMontage* DodgeBackMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge") UAnimMontage* DodgeLeftMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge") UAnimMontage* DodgeRightMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge") float DodgePlayRate = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge") float DodgeStaminaCost = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge") float ExhaustedStaminaThreshold = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge") float ExhaustedDodgePlayRate = 0.6f;

	/** Play rate for attacks when out of stamina */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float ExhaustedAttackPlayRate = 0.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge", meta = (ClampMin = "0.0")) float DodgeCancelDelay = 0.3f;

	/** How far through the air attack landing before dodge cancel opens (0.0-1.0, where 0.65 = 65% committed) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Air Attack", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AirAttackLandCancelPercent = 0.65f;

	/** Seconds into a dodge before another dodge can chain in */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge", meta = (ClampMin = "0.0"))
	float DodgeChainDelay = 0.4f;

	/** Seconds into a hit reaction before dodge can cancel it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dodge", meta = (ClampMin = "0.0"))
	float HurtCancelDelay = 0.2f;

	// -- Attack ----------------------------------------------------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack") TArray<UAnimMontage*> SwordComboMontages;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack") TArray<UAnimMontage*> ShieldComboMontages;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack") float SwordStaminaCost = 15.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack") float ShieldStaminaCost = 20.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack", meta = (ClampMin = "0.0")) float ComboWindowDelay = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack", meta = (ClampMin = "0.0")) float ComboBlendTime = 0.15f;

	// -- Air Attack (SSH) -------------------------------------------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Air Attack") UAnimMontage* AirAttackBeginMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Air Attack") UAnimMontage* AirAttackLoopMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Air Attack") UAnimMontage* AirAttackLandMontage;

	// -- Weapon Trace ----------------------------------------------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponTrace") float TraceRadius = 20.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponTrace") float WeaponDamage = 20.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponTrace") bool bShowTraceDebug = false;

	// -- Guard -----------------------------------------------------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guard") UAnimMontage* GuardBeginMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guard") UAnimMontage* GuardIdleMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guard") UAnimMontage* GuardEndMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guard") UAnimMontage* GuardHitLightMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guard") UAnimMontage* GuardHitHeavyMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guard") UAnimMontage* GuardBreakStunMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guard") UAnimMontage* StunEndMontage;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Guard") bool bIsGuarding = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guard", meta = (ClampMin = "0.0", ClampMax = "1.0")) float GuardDamageReduction = 0.7f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guard", meta = (ClampMin = "0.0")) float GuardStaminaCostMultiplier = 1.5f;

	// -- Hurt / Death ----------------------------------------------------
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hurt") UAnimMontage* HurtFrontMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hurt") UAnimMontage* HurtBackMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hurt") UAnimMontage* HurtLeftMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hurt") UAnimMontage* HurtRightMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hurt") UAnimMontage* HurtHeavyMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hurt") UAnimMontage* GetupMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hurt") UAnimMontage* AirHurtBeginMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hurt") UAnimMontage* AirHurtLoopMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hurt") UAnimMontage* AirHurtEndMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hurt") UAnimMontage* Die01Montage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hurt") UAnimMontage* Die02Montage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hurt", meta = (ClampMin = "0.0")) float HeavyDamageThreshold = 30.f;

	// -- VFX
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	class UNiagaraSystem* BlockSparkVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	class UNiagaraSystem* GuardBreakSparkVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	class UNiagaraSystem* BloodHitVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	class UNiagaraSystem* HeavyBloodHitVFX;

	/** Scale for the blood effects */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	float BloodVFXScale = 1.0f;

	/** Blood burst VFX when the player dies */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	class UNiagaraSystem* DeathBloodVFX;

	/** Sword trail particle (Cascade) activated during weapon swings */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	UParticleSystem* SwordTrailVFX;

	/** Socket where the sword trail starts */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	FName SwordTrailStartSocket = FName("hand_r");

	/** Socket where the sword trail ends */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VFX")
	FName SwordTrailEndSocket = FName("WeaponTraceEnd");

	// -- Audio ------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Attack")
	TArray<USoundBase*> SwordSwingSounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Attack")
	TArray<USoundBase*> HitImpactSounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Attack")
	USoundBase* ShieldBashSound;

	/** SSH shield block — 5 sounds, picked at random */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Defence")
	TArray<USoundBase*> ShieldBlockSounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Defence", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float ShieldBlockVolume = 1.0f;

	/** 2H sword block — single sound with pitch variation */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Defence")
	USoundBase* SwordBlockSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Defence", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float SwordBlockVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Defence", meta = (ClampMin = "0.5", ClampMax = "1.5"))
	float SwordBlockPitchMin = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Defence", meta = (ClampMin = "0.5", ClampMax = "1.5"))
	float SwordBlockPitchMax = 1.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Defence")
	USoundBase* GuardBreakSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Defence")
	USoundBase* DodgeRollSound;

	// -- Footsteps ---------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Footsteps")
	TArray<USoundBase*> FootstepSounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Footsteps", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float FootstepVolume = 0.4f;

	/** Ground speed below which no footsteps play */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Footsteps", meta = (ClampMin = "0.0"))
	float FootstepSpeedThreshold = 50.f;

	/** Time between footsteps at the reference speed (600 = default run speed) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Footsteps", meta = (ClampMin = "0.1"))
	float FootstepBaseInterval = 0.35f;

	/** The speed that FootstepBaseInterval is tuned for — steps play faster above this, slower below */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Footsteps", meta = (ClampMin = "100.0"))
	float FootstepReferenceSpeed = 600.f;

	/** Pitch variation range for footsteps (±) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Footsteps", meta = (ClampMin = "0.0", ClampMax = "0.3"))
	float FootstepPitchVariation = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|State")
	TArray<USoundBase*> HurtGruntSounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|State")
	USoundBase* HeavyHurtSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|State")
	USoundBase* DeathSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Potion")
	USoundBase* PotionDrinkSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Potion")
	USoundBase* PotionHealSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Potion")
	USoundBase* PotionEmptySound;

	// -- Volume Controls --------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Volume", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float AttackSoundVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Volume", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float SwordSwingVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Volume", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float HitImpactVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Volume", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float ShieldBashVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Volume", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float DefenceSoundVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Volume", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float StateSoundVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Volume", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float PotionSoundVolume = 1.0f;

	// -- Controller Rumble -------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rumble")
	UForceFeedbackEffect* LightRumble;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rumble")
	UForceFeedbackEffect* MediumRumble;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rumble")
	UForceFeedbackEffect* HeavyRumble;

	// -- Music (all managed from player) --------------------------------------
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Music")
	USoundBase* DungeonMusic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Music")
	USoundBase* BossFightMusic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Music", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float MusicVolume = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio|Music", meta = (ClampMin = "0.0"))
	float MusicFadeDuration = 2.0f;

	UPROPERTY()
	UAudioComponent* MusicComponent;

	bool bBossMusicPlaying = false;

	void StartBossMusic();
	void StopBossMusic();

	// -- Fog Wall Walk-Through (called by AFogWallInteraction) ----------------

	/** Begin walking through the fog wall. Locks all player input and walks forward. */
	void BeginFogWallWalkThrough(FVector Direction, float Speed);

	/** End the walk-through. Restores player control. */
	void EndFogWallWalkThrough();

	UFUNCTION(BlueprintPure, Category = "FogWall")
	bool IsWalkingThroughFogWall() const { return bIsWalkingThroughFogWall; }

	// -- UI Getters (for HUD widgets) -----------------------------------------

	UFUNCTION(BlueprintPure, Category = "UI")
	bool IsTwoHanded() const { return bIsTwoHanded; }

	UFUNCTION(BlueprintPure, Category = "UI")
	int32 GetCurrentPotions() const { return CurrentPotions; }

	UFUNCTION(BlueprintPure, Category = "UI")
	int32 GetMaxPotions() const { return MaxPotions; }

protected:

	// -- Health Potion ----------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Potion")
	UAnimMontage* PotionMontage;

	/** Plays when the player tries to drink but has no potions left */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Potion")
	UAnimMontage* PotionEmptyMontage;

	/** How much health is restored per potion */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Potion")
	float PotionHealAmount = 40.f;

	/** Max potions the player starts with */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Potion")
	int32 MaxPotions = 3;

	/** Current potion count */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Potion")
	int32 CurrentPotions = 3;

	/** Seconds into the drinking animation before health is restored */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Potion", meta = (ClampMin = "0.0"))
	float PotionHealDelay = 0.8f;

	/** VFX spawned on the player when healing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Potion")
	class UNiagaraSystem* PotionHealVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Potion")
	float PotionHealVFXScale = 1.0f;

	// -- Game Feel ---------------------------------------------------------

	/** Duration of the freeze-frame on hit (seconds). 0 = disabled. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameFeel", meta = (ClampMin = "0.0"))
	float HitstopDuration = 0.05f;

	/** Camera shake played when the player takes a heavy hit */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameFeel")
	TSubclassOf<UCameraShakeBase> HeavyHitCameraShake;

	// -- Two-Hand Weapon System -------------------------------------------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WeaponStyle")
	bool bIsTwoHanded = false;

	/** Transition anim: sheathe shield, draw greatsword */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponStyle")
	UAnimMontage* SwapToTwoHandMontage;

	/** Transition anim: sheathe greatsword, draw sword+shield */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponStyle")
	UAnimMontage* SwapToSwordShieldMontage;

	/** Reference to the sword mesh component (auto-found like shield) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponStyle")
	USceneComponent* SwordMeshRef;

	/** Sword position offset when in 2H mode */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponStyle")
	FVector TH_SwordLocationOffset = FVector::ZeroVector;

	/** Sword rotation offset when in 2H mode */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponStyle")
	FRotator TH_SwordRotationOffset = FRotator::ZeroRotator;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WeaponStyle")
	USceneComponent* ShieldMeshRef;

	// -- 2H Attacks
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Attack")
	TArray<UAnimMontage*> TH_ComboMontages;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Attack")
	float TH_StaminaCost = 20.f;

	// -- 2H Air Attack
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Air Attack") UAnimMontage* TH_AirAttackBeginMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Air Attack") UAnimMontage* TH_AirAttackLoopMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Air Attack") UAnimMontage* TH_AirAttackLandMontage;

	// -- 2H Dodge
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Dodge")
	UAnimMontage* TH_DodgeForwardMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Dodge")
	UAnimMontage* TH_DodgeBackMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Dodge")
	UAnimMontage* TH_DodgeLeftMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Dodge")
	UAnimMontage* TH_DodgeRightMontage;

	// -- 2H Guard
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Guard")
	UAnimMontage* TH_GuardBeginMontage;

	/** Percentage of damage blocked in 2H mode (0.5 = 50% blocked, 50% chip) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Guard", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TH_GuardDamageReduction = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Guard")
	UAnimMontage* TH_GuardEndMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Guard")
	UAnimMontage* TH_GuardHitLightMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Guard")
	UAnimMontage* TH_GuardHitHeavyMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Guard")
	UAnimMontage* TH_GuardBreakStunMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Guard")
	UAnimMontage* TH_StunEndMontage;

	// -- 2H Hurt / Death
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Hurt")
	UAnimMontage* TH_HurtFrontMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Hurt")
	UAnimMontage* TH_HurtBackMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Hurt")
	UAnimMontage* TH_HurtLeftMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Hurt")
	UAnimMontage* TH_HurtRightMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Hurt")
	UAnimMontage* TH_HurtHeavyMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Hurt")
	UAnimMontage* TH_GetupMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Hurt")
	UAnimMontage* TH_AirHurtBeginMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Hurt")
	UAnimMontage* TH_AirHurtLoopMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Hurt")
	UAnimMontage* TH_AirHurtEndMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Hurt")
	UAnimMontage* TH_Die01Montage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Hurt")
	UAnimMontage* TH_Die02Montage;

	// -- 2H Potion
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Potion")
	UAnimMontage* TH_PotionMontage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2H Potion")
	UAnimMontage* TH_PotionEmptyMontage;

	// -- Heavy Attack (2H only) -------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heavy Attack")
	UAnimMontage* ChargeBeginMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heavy Attack")
	UAnimMontage* ChargeLoopMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heavy Attack")
	UAnimMontage* ChargeLungeMontage;

	/** Maximum seconds the charge can build up */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heavy Attack", meta = (ClampMin = "0.5"))
	float MaxChargeTime = 2.5f;

	/** Base damage for the lunge at zero charge */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heavy Attack")
	float HeavyAttackBaseDamage = 30.f;

	/** Maximum damage multiplier at full charge (e.g. 3.0 = 3x base damage) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heavy Attack")
	float HeavyAttackMaxMultiplier = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Heavy Attack")
	float HeavyAttackStaminaCost = 30.f;

public:
	ASoulsLikeDemoCharacter();
	virtual void Tick(float DeltaTime) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintCallable, Category = "WeaponTrace") void StartWeaponTrace(FName StartSocket, FName EndSocket);
	UFUNCTION(BlueprintCallable, Category = "WeaponTrace") void EndWeaponTrace();

protected:
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void BeginPlay() override;
	virtual void Landed(const FHitResult& Hit) override;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Dodge();
	void OnAttackPressed();
	void OnGuardPressed();
	void OnGuardReleased();
	void UsePotion();
	void SwapWeaponStyle();

public:
	UFUNCTION(BlueprintCallable, Category = "Input") virtual void DoMove(float Right, float Forward);
	UFUNCTION(BlueprintCallable, Category = "Input") virtual void DoLook(float Yaw, float Pitch);
	UFUNCTION(BlueprintCallable, Category = "Input") virtual void DoJumpStart();
	UFUNCTION(BlueprintCallable, Category = "Input") virtual void DoJumpEnd();

	FORCEINLINE USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	FORCEINLINE UCameraComponent* GetFollowCamera() const { return FollowCamera; }
	FORCEINLINE ULockOnComponent* GetLockOnComponent() const { return LockOnComponent; }
	FORCEINLINE UHealthComponent* GetHealthComponent() const { return HealthComponent; }
	FORCEINLINE UStaminaComponent* GetStaminaComponent() const { return StaminaComponent; }

private:
	// -- Dodge state
	bool bIsDodging = false;
	bool bRollHasIFrames = true;
	bool bDodgeCancelWindowOpen = false;
	bool bCanChainDodge = false;
	bool bCanCancelHurt = false;
	FTimerHandle DodgeCancelTimerHandle;
	FTimerHandle DodgeChainTimerHandle;
	FTimerHandle HurtCancelTimerHandle;
	void OpenDodgeCancelWindow();
	void OpenDodgeChainWindow();
	void OpenHurtCancelWindow();
	UAnimMontage* SelectDodgeMontage() const;
	UFUNCTION() void OnDodgeMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	// -- Guard state
	bool bIsGuardBroken = false;
	UFUNCTION() void OnGuardBeginMontageEnded(UAnimMontage* Montage, bool bInterrupted);
	UFUNCTION() void OnGuardBreakStunEnded(UAnimMontage* Montage, bool bInterrupted);
	UFUNCTION() void OnStunEndEnded(UAnimMontage* Montage, bool bInterrupted);
	void PlayGuardBreak();
	void PlayGuardHitReaction(float OriginalDamage);
	UFUNCTION() void OnGuardHitEnded(UAnimMontage* Montage, bool bInterrupted);

	// -- Attack state
	bool bIsAttacking = false;
	int32 ComboIndex = 0;
	bool bComboWindowOpen = false;
	bool bComboQueued = false;
	bool bQueuedAsShield = false;
	FTimerHandle ComboWindowTimerHandle;
	void OpenComboWindow();
	void HandleAttackInput(bool bShield);
	void PlayComboMontage(bool bShield);
	void ResetCombo();
	UFUNCTION() void OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	// -- Weapon trace state
	bool bIsTracing = false;
	FName CurrentTraceStart;
	FName CurrentTraceEnd;
	UPROPERTY() TArray<AActor*> HitActorsThisSwing;
	void PerformWeaponTrace();

	// -- Hurt / Death state
	bool bIsDead = false;
	bool bIsHurt = false;
	bool bKnockdownFromHeavyOrAir = false;
	bool bIsAirHurt = false;
	bool bIsAirAttacking = false;
	bool bLastHitWasGuarded = false;
	bool bLastHitCausedGuardBreak = false;
	float LastOriginalDamage = 0.f;

	FTimerHandle KnockdownTimerHandle;
	FTimerHandle AirHurtEndTimerHandle;

	UFUNCTION() void OnDamageTaken(AActor* DamagedActor, float Damage, const class UDamageType* DamageType, class AController* InstigatedBy, AActor* DamageCauser);

	void PlayDirectionalHurt(AActor* DamageCauser);
	void PlayHeavyHurt();
	void PlayAirHurt();
	void InterruptActions();

	UFUNCTION() void OnHurtMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	/** Timer-based: fires when heavy knockdown montage duration elapses */
	void OnHeavyKnockdownFinished();

	UFUNCTION() void OnAirHurtBeginEnded(UAnimMontage* Montage, bool bInterrupted);

	/** Timer-based: fires when air hurt end montage duration elapses */
	void OnAirLandingFinished();

	void PlayGetupOrDie();

	UFUNCTION() void OnGetupEnded(UAnimMontage* Montage, bool bInterrupted);

	void HandleDeath();

	// -- Potion state
	bool bIsUsingPotion = false;
	FTimerHandle PotionHealTimerHandle;

	void ApplyPotionHeal();
	UFUNCTION() void OnPotionMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	// -- Hitstop
	FTimerHandle HitstopTimerHandle;
	TWeakObjectPtr<AActor> HitstopOtherActor;
	void ApplyHitstop(AActor* OtherActor);
	void EndHitstop();

	// -- Sword Trail
	UPROPERTY()
	UParticleSystemComponent* ActiveSwordTrail = nullptr;

	// -- Weapon swap
	bool bIsSwappingWeapon = false;
	FVector SSH_SwordLocation;   // stores original sword position for restoring
	FRotator SSH_SwordRotation;  // stores original sword rotation for restoring
	UFUNCTION() void OnSwapMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	// -- Heavy attack state
	bool bIsCharging = false;
	bool bIsLunging = false;
	float ChargeStartTime = 0.f;
	float CurrentHeavyDamage = 0.f;

	void OnHeavyAttackPressed();
	void OnHeavyAttackReleased();
	void StartChargeLunge();
	UFUNCTION() void OnChargeBeginEnded(UAnimMontage* Montage, bool bInterrupted);
	UFUNCTION() void OnLungeMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	// -- Air attack
	void StartAirAttack();
	UFUNCTION() void OnAirAttackBeginEnded(UAnimMontage* M, bool bI);
	UFUNCTION() void OnAirAttackLandEnded(UAnimMontage* M, bool bI);

	void PlayRumble(UForceFeedbackEffect* Effect);

	// -- Fog wall walk-through state
	bool bIsWalkingThroughFogWall = false;
	FVector FogWallWalkDirection = FVector::ZeroVector;
	float FogWallWalkSpeed = 200.f;
	float PreFogWallWalkSpeed = 600.f;

	// -- Footstep state
	float FootstepTimer = 0.f;
	int32 LastFootstepIndex = -1;
};