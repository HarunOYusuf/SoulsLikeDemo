#include "StaminaComponent.h"

UStaminaComponent::UStaminaComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UStaminaComponent::BeginPlay()
{
	Super::BeginPlay();
	CurrentStamina = MaxStamina;
}

void UStaminaComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	TimeSinceLastUse += DeltaTime;

	// Don't regen if paused (e.g. guarding) or if still in the delay window
	if (bRegenPaused || TimeSinceLastUse < RegenDelay || CurrentStamina >= MaxStamina)
	{
		return;
	}

	CurrentStamina = FMath::Min(CurrentStamina + RegenRate * DeltaTime, MaxStamina);
	OnStaminaChanged.Broadcast(CurrentStamina, MaxStamina);
}

bool UStaminaComponent::ConsumeStamina(float Amount)
{
	if (CurrentStamina <= 0.f)
	{
		return false;
	}

	CurrentStamina = FMath::Max(CurrentStamina - Amount, 0.f);
	TimeSinceLastUse = 0.f;
	OnStaminaChanged.Broadcast(CurrentStamina, MaxStamina);
	return true;
}

void UStaminaComponent::SetRegenPaused(bool bPaused)
{
	bRegenPaused = bPaused;
}