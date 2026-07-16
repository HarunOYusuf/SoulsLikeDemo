#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "BossWeaponTraceNotifyState.generated.h"

/**
 * Drop onto BOSS attack montages.
 * Traces from the boss weapon hand to the weapon tip.
 */
UCLASS(DisplayName = "Boss Weapon Trace")
class SOULSLIKEDEMO_API UBossWeaponTraceNotifyState : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	virtual FString GetNotifyName_Implementation() const override;
};