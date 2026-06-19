#include "StaminaComponent.h"

UStaminaComponent::UStaminaComponent()
{
	PrimaryComponentTick.bCanEverTick = true; // needed for regen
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

	// Wait out the delay, and stop once full
	if (TimeSinceLastUse < RegenDelay || CurrentStamina >= MaxStamina)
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
		return false; // exhausted — can't act
	}

	CurrentStamina = FMath::Max(CurrentStamina - Amount, 0.f);
	TimeSinceLastUse = 0.f; // reset the regen delay
	OnStaminaChanged.Broadcast(CurrentStamina, MaxStamina);
	return true;
}