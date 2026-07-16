#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Targetable.h"
#include "BossCharacter.generated.h"

class UHealthComponent;
class UAnimMontage;

UENUM(BlueprintType)
enum class EBossState : uint8
{
	Inactive,
	Aggro,
	Idle,
	Approach,
	Chase,
	MeleeCombo,
	GroundSlam,
	LeapWindup,
	LeapAir,
	LeapLand,
	Recovery,
	Flinch,
	Returning,    // Walking back to spawn after player death
	Dead
};

UCLASS()
class SOULSLIKEDEMO_API ABossCharacter : public ACharacter, public ITargetable
{
	GENERATED_BODY()

public:
	ABossCharacter();
	virtual void Tick(float DeltaTime) override;
	virtual void BeginPlay() override;

	virtual bool CanBeTargeted_Implementation() const override;
	virtual FVector GetLockOnLocation_Implementation() const override;

	UFUNCTION(BlueprintCallable, Category = "Boss WeaponTrace")
	void StartBossWeaponTrace(FName StartSocket, FName EndSocket);

	UFUNCTION(BlueprintCallable, Category = "Boss WeaponTrace")
	void EndBossWeaponTrace();

	UFUNCTION(BlueprintPure, Category = "Boss AI")
	bool IsInCombat() const { return CurrentState != EBossState::Inactive && CurrentState != EBossState::Dead && CurrentState != EBossState::Returning; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UHealthComponent* HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boss AI")
	EBossState CurrentState = EBossState::Inactive;

	// -- Aggro
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI")
	float AggroRange = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI")
	UAnimMontage* AggroMontage;

	/** Kneeling pose — played when boss is inactive or returns to spawn */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI")
	UAnimMontage* KneelMontage;

	// -- Ranges
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI")
	float MeleeRange = 350.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI")
	float GroundSlamRange = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI")
	float LeapSlamMinRange = 800.f;

	// -- Timing
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI")
	float IdleMinTime = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI")
	float IdleMaxTime = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI")
	float RecoveryTime = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI")
	int32 MaxConsecutiveAttacks = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI")
	float BreatherMinTime = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI")
	float BreatherMaxTime = 2.0f;

	// -- Movement
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI")
	float WalkSpeed = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI")
	float RunSpeed = 650.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI")
	float ApproachToChaseTime = 1.5f;

	// -- Melee Attacks (individual, chained into combos)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	UAnimMontage* Attack1Montage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	UAnimMontage* Attack2Montage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	UAnimMontage* Attack3Montage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	UAnimMontage* Attack4Montage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	int32 MinComboLength = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	int32 MaxComboLength = 4;

	/** How far through an attack before the next chains in (0.5 = halfway) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks", meta = (ClampMin = "0.3", ClampMax = "0.9"))
	float ComboChainPercent = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks", meta = (ClampMin = "0.0"))
	float ComboBlendTime = 0.10f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	float MeleeDamage = 20.f;

	/** Damage for Attack 3 and 4 (the paired heavy hits) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	float HeavyMeleeDamage = 30.f;

	// -- Ground Slam
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	UAnimMontage* GroundSlamWindupMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	UAnimMontage* GroundSlamImpactMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	float GroundSlamDamage = 35.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	float GroundSlamAOERadius = 500.f;

	/** Seconds into the impact animation before the AOE damage fires */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks", meta = (ClampMin = "0.0"))
	float GroundSlamImpactDelay = 0.4f;

	// -- Leap Slam
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	UAnimMontage* LeapJumpMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	UAnimMontage* LeapFallLoopMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	UAnimMontage* LeapLandMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	float LeapSlamDamage = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	float LeapSlamRadius = 350.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	float LeapUpForce = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Attacks")
	float LeapForwardForce = 350.f;

	// -- Chances
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float GroundSlamChance = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LeapSlamChance = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ReattackChance = 0.6f;

	// -- Poise
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Poise")
	float PoiseThreshold = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Poise")
	float PoiseRegenRate = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Poise")
	float PoiseRegenDelay = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Poise")
	UAnimMontage* FlinchMontage;

	// -- Death
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI")
	UAnimMontage* DeathMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss AI")
	bool bShowDebug = false;
	bool bPendingReturnAfterAttack = false;

	UPROPERTY(EditAnywhere, Category = "Boss AI")
	float FacePlayerSpeed = 8.f;

	// -- Weapon Trace
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss WeaponTrace")
	float BossTraceRadius = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss WeaponTrace")
	bool bShowBossTraceDebug = true;

	// -- VFX
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss VFX")
	class UNiagaraSystem* BossBloodVFX;

	/** Bigger blood effect when the boss gets poise broken */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss VFX")
	class UNiagaraSystem* BossFlinchBloodVFX;

	/** Blood burst VFX when the boss dies */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss VFX")
	class UNiagaraSystem* BossDeathBloodVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss VFX")
	float BossVFXScale = 2.0f;

	// -- Game Feel
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss GameFeel", meta = (ClampMin = "0.0"))
	float BossHitstopDuration = 0.06f;

	/** Camera shake when boss lands heavy attacks on the player */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss GameFeel")
	TSubclassOf<UCameraShakeBase> BossHeavyHitShake;

	/** Camera shake when boss does ground slam or leap slam */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss GameFeel")
	TSubclassOf<UCameraShakeBase> BossSlamShake;

	/** VFX for the ground slam AOE shockwave */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss VFX")
	class UNiagaraSystem* GroundSlamVFX;

	/** Charge-up VFX attached to the weapon during ground slam windup */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss VFX")
	class UNiagaraSystem* GroundSlamChargeVFX;

	/** 4-way explosion VFX when the hammer hits the ground */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss VFX")
	class UNiagaraSystem* GroundSlamExplodeVFX;

	/** Bone/socket name on the boss skeleton where the charge VFX attaches */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss VFX")
	FName WeaponVFXSocket = FName("hand_r");

	/** VFX for the leap slam landing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss VFX")
	class UNiagaraSystem* LeapSlamVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss VFX")
	float SlamVFXScale = 3.0f;

	/** The default radius of your slam Niagara system at scale 1.0. The code auto-calculates the scale to match GroundSlamAOERadius. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss VFX")
	float SlamVFXBaseRadius = 100.f;

	// -- Audio ------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio")
	TArray<USoundBase*> BossSwingSounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio")
	TArray<USoundBase*> BossHitImpactSounds;

	/** Club/weapon impact on environment (ground, walls) — pick a heavy thud/slam */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio")
	TArray<USoundBase*> BossWeaponImpactSounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio|Volume", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float BossWeaponImpactVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio")
	USoundBase* GroundSlamSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio")
	USoundBase* LeapSlamSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio")
	USoundBase* BossAggroSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio")
	USoundBase* BossFlinchSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio")
	USoundBase* BossDeathSound;

	// -- Boss Volume Controls

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio|Volume", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float BossAttackVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio|Volume", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float BossSlamVolume = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio|Volume", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float BossStateVolume = 1.0f;

	// -- Boss Voice Lines

	/** Plays once when the boss first aggros ("You're walking into your doom!") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio|Voice")
	USoundBase* BossEncounterVoice;

	/** Grunt/roar on leap slam start */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio|Voice")
	USoundBase* BossLeapVoice;

	/** Random threat lines during idle — picked randomly with cooldown */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio|Voice")
	TArray<USoundBase*> BossThreatVoices;

	/** Chance per idle phase to play a threat line (0.0 to 1.0) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio|Voice", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ThreatVoiceChance = 0.2f;

	/** Minimum seconds between threat voice lines */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio|Voice", meta = (ClampMin = "0.0"))
	float ThreatVoiceCooldown = 8.0f;

	/** Seconds after encounter voice before threat voices can play */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio|Voice", meta = (ClampMin = "0.0"))
	float EncounterVoiceBlockDuration = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss Audio|Voice", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float BossVoiceVolume = 1.0f;

	/** Vertical offset for ground slam VFX (positive = up, negative = down) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss VFX")
	float SlamVFXZOffset = 0.f;

	/** Vertical offset for leap slam VFX (tuned separately because boss lands from the air) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Boss VFX")
	float LeapSlamVFXZOffset = 0.f;

private:
	void SetState(EBossState NewState);

	void TickInactive(float DeltaTime);
	void TickAggro(float DeltaTime);
	void TickIdle(float DeltaTime);
	void TickApproach(float DeltaTime);
	void TickChase(float DeltaTime);
	void TickMeleeCombo(float DeltaTime);
	void TickGroundSlam(float DeltaTime);
	void TickLeapWindup(float DeltaTime);
	void TickLeapAir(float DeltaTime);
	void TickLeapLand(float DeltaTime);
	void TickRecovery(float DeltaTime);
	void TickFlinch(float DeltaTime);
	void TickReturning(float DeltaTime);

	void ChooseNextAction();
	bool IsPlayerDead() const;

	// -- Player
	UPROPERTY() ACharacter* PlayerRef = nullptr;
	FVector SpawnLocation;
	FRotator SpawnRotation;
	float GetDistToPlayer() const;
	void FacePlayer(float DeltaTime);
	void SnapFacePlayer();
	void MoveTowardPlayer(float Speed);

	// -- Attack tracking
	int32 ConsecutiveAttackCount = 0;
	float CurrentIdleWait = 0.f;

	// -- Melee combo
	int32 CurrentComboHit = 0;
	int32 TargetComboLength = 1;
	float CurrentAttackDamage = 20.f;
	FTimerHandle ComboChainTimerHandle;

	void StartMeleeCombo();
	void PlayNextComboHit();
	UAnimMontage* GetAttackMontage(int32 Index) const;
	void OnComboChainTimer();
	UFUNCTION() void OnLastComboHitEnded(UAnimMontage* Montage, bool bInterrupted);

	// -- Ground Slam
	FTimerHandle GroundSlamChainTimer;
	FTimerHandle GroundSlamDamageTimer;

	/** Active charge effect attached to weapon — destroyed on slam impact */
	UPROPERTY()
	class UNiagaraComponent* ActiveChargeVFX = nullptr;
	void StartGroundSlam();
	void OnWindupFinished();
	UFUNCTION() void OnGroundSlamImpactEnded(UAnimMontage* Montage, bool bInterrupted);
	void ApplyGroundSlamDamage();

	// -- Leap
	void StartLeapSlam();
	UFUNCTION() void OnLeapJumpEnded(UAnimMontage* Montage, bool bInterrupted);
	UFUNCTION() void OnLeapLandEnded(UAnimMontage* Montage, bool bInterrupted);
	void ApplyLeapSlamDamage();

	// -- Poise
	float CurrentPoiseDamage = 0.f;
	float TimeSinceLastPoiseHit = 0.f;
	UFUNCTION() void OnBossDamaged(AActor* DamagedActor, float Damage, const class UDamageType* DamageType, class AController* InstigatedBy, AActor* DamageCauser);

	// -- Death
	UFUNCTION() void OnBossDeath(AActor* Killer);

	float StateTimer = 0.f;
	float CurrentMoveSpeed = 0.f;
	float LastThreatVoiceTime = -99.f;
	bool bEncounterVoicePlayed = false;
	float EncounterVoicePlayedTime = 0.f;

	// -- Weapon trace state
	bool bIsBossTracing = false;

	// -- Hitstop
	FTimerHandle BossHitstopTimerHandle;
	TWeakObjectPtr<AActor> BossHitstopOtherActor;
	void ApplyBossHitstop(AActor* OtherActor);
	void EndBossHitstop();
	FName BossTraceStart;
	FName BossTraceEnd;
	UPROPERTY() TArray<AActor*> BossHitActors;
	bool bHasHitEnvironmentThisSwing = false;
	void PerformBossWeaponTrace();
};