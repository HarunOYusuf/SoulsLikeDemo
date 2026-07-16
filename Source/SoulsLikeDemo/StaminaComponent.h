#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StaminaComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnStaminaChanged, float, CurrentStamina, float, MaxStamina);

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class SOULSLIKEDEMO_API UStaminaComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStaminaComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stamina")
	float MaxStamina = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stamina")
	float CurrentStamina = 100.f;

	/** Stamina restored per second */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stamina")
	float RegenRate = 25.f;

	/** Seconds to wait after spending before regen resumes */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stamina")
	float RegenDelay = 1.0f;

	UPROPERTY(BlueprintAssignable, Category = "Stamina")
	FOnStaminaChanged OnStaminaChanged;

	/** Spend stamina. Returns false only if completely exhausted. */
	UFUNCTION(BlueprintCallable, Category = "Stamina")
	bool ConsumeStamina(float Amount);

	UFUNCTION(BlueprintPure, Category = "Stamina")
	bool IsExhausted() const { return CurrentStamina <= 0.f; }

	UFUNCTION(BlueprintPure, Category = "Stamina")
	float GetStaminaPercent() const { return MaxStamina > 0.f ? CurrentStamina / MaxStamina : 0.f; }

	/** Pause or resume stamina regeneration (e.g. while guarding) */
	UFUNCTION(BlueprintCallable, Category = "Stamina")
	void SetRegenPaused(bool bPaused);

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	float TimeSinceLastUse = 0.f;
	bool bRegenPaused = false;
};