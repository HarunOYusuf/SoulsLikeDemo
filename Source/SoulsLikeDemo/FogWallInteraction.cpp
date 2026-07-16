#include "FogWallInteraction.h"
#include "BossCharacter.h"
#include "HealthComponent.h"
#include "SoulsLikeDemoCharacter.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AFogWallInteraction::AFogWallInteraction()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	WallCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("WallCollision"));
	WallCollision->SetupAttachment(SceneRoot);
	WallCollision->SetBoxExtent(FVector(30.f, 200.f, 200.f));
	WallCollision->SetRelativeLocation(FVector::ZeroVector);
	WallCollision->SetCollisionProfileName(TEXT("BlockAll"));
	WallCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
}

void AFogWallInteraction::BeginPlay()
{
	Super::BeginPlay();

	if (BossRef)
	{
		UHealthComponent* BossHealth = BossRef->FindComponentByClass<UHealthComponent>();
		if (BossHealth)
		{
			BossHealth->OnDeath.AddDynamic(this, &AFogWallInteraction::OnBossKilled);
		}
	}
}

void AFogWallInteraction::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// ── ENTERING: check if the player has cleared the wall ──────────────
	if (bIsEntering && EnteringPlayer)
	{
		FVector WallToPlayer = EnteringPlayer->GetActorLocation() - GetActorLocation();
		float DistPastWall = FVector::DotProduct(WallToPlayer, EnterDirection);

		if (DistPastWall >= ClearDistance)
		{
			FinishWalkThrough();
		}
		return;
	}

	// ── PROXIMITY CHECK: detect player approaching ──────────────────────
	if (bPlayerInside || bBossDefeated) return;

	ASoulsLikeDemoCharacter* PlayerChar = Cast<ASoulsLikeDemoCharacter>(
		UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
	if (!PlayerChar) return;

	float Dist = FVector::Dist(PlayerChar->GetActorLocation(), GetActorLocation());
	if (Dist > InteractionRange) return;

	// Only trigger from the approach side
	FVector ToPlayer = (PlayerChar->GetActorLocation() - GetActorLocation()).GetSafeNormal();
	if (FVector::DotProduct(GetActorForwardVector(), ToPlayer) > 0.f) return;

	// Don't trigger if dead
	UHealthComponent* PlayerHealth = PlayerChar->GetHealthComponent();
	if (PlayerHealth && PlayerHealth->IsDead()) return;

	// ── START WALK-THROUGH ──────────────────────────────────────────────
	bIsEntering = true;
	EnteringPlayer = PlayerChar;
	EnterDirection = GetActorForwardVector();

	// Tell the player to walk through — the player handles its own movement
	PlayerChar->BeginFogWallWalkThrough(EnterDirection, WalkThroughSpeed);

	// Drop the wall so the player can pass
	WallCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AFogWallInteraction::FinishWalkThrough()
{
	bIsEntering = false;
	bPlayerInside = true;

	// Wall goes solid — player is on the other side
	WallCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

	if (EnteringPlayer)
	{
		// Give control back to the player
		EnteringPlayer->EndFogWallWalkThrough();

		// Start boss music
		EnteringPlayer->StartBossMusic();
	}
}

// ═════════════════════════════════════════════════════════════════════════

void AFogWallInteraction::OnBossKilled(AActor* Killer)
{
	bBossDefeated = true;
	WallCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	GetWorldTimerManager().SetTimer(FogRemoveHandle, this,
		&AFogWallInteraction::RemoveFogWall, FogWallRemoveDelay, false);
}

void AFogWallInteraction::RemoveFogWall()
{
	if (FogWallVFXActor)
	{
		UFunction* DisableFunc = FogWallVFXActor->FindFunction(FName("DisableWall"));
		if (DisableFunc)
		{
			FogWallVFXActor->ProcessEvent(DisableFunc, nullptr);
		}
		else
		{
			FogWallVFXActor->SetActorHiddenInGame(true);
			FogWallVFXActor->SetActorEnableCollision(false);
		}
	}
}