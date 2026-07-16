#include "BossWeaponTraceNotifyState.h"
#include "BossCharacter.h"

void UBossWeaponTraceNotifyState::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	if (!MeshComp) return;

	if (ABossCharacter* Boss = Cast<ABossCharacter>(MeshComp->GetOwner()))
	{
		Boss->StartBossWeaponTrace(FName("upper_arm_r"), FName("BossWeaponTraceEnd"));

	}
}

void UBossWeaponTraceNotifyState::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	if (!MeshComp) return;

	if (ABossCharacter* Boss = Cast<ABossCharacter>(MeshComp->GetOwner()))
	{
		Boss->EndBossWeaponTrace();
	}
}

FString UBossWeaponTraceNotifyState::GetNotifyName_Implementation() const
{
	return TEXT("Boss Weapon Trace");
}