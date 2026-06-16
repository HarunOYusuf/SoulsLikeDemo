#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Targetable.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UTargetable : public UInterface
{
	GENERATED_BODY()
};

class ITargetable
{
	GENERATED_BODY()

public:
	/** Can this actor currently be locked onto? (e.g. false when dead) */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Targeting")
	bool CanBeTargeted() const;

	/** World location the lock-on focuses on (e.g. a chest socket). */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Targeting")
	FVector GetLockOnLocation() const;
};