#include "WeaponTraceNotifyState.h"
#include "SoulsLikeDemoCharacter.h"

// == Sword Trace ==============================================================

void UWeaponTraceNotifyState::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (!MeshComp) return;

	if (ASoulsLikeDemoCharacter* Character = Cast<ASoulsLikeDemoCharacter>(MeshComp->GetOwner()))
	{
		Character->StartWeaponTrace(FName("hand_r"), FName("SwordTraceEnd"));
	}
}

void UWeaponTraceNotifyState::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (!MeshComp) return;

	if (ASoulsLikeDemoCharacter* Character = Cast<ASoulsLikeDemoCharacter>(MeshComp->GetOwner()))
	{
		Character->EndWeaponTrace();
	}
}

FString UWeaponTraceNotifyState::GetNotifyName_Implementation() const
{
	return TEXT("Sword Trace");
}

// == Shield Trace =============================================================

void UShieldTraceNotifyState::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (!MeshComp) return;

	if (ASoulsLikeDemoCharacter* Character = Cast<ASoulsLikeDemoCharacter>(MeshComp->GetOwner()))
	{
		Character->StartWeaponTrace(FName("hand_l"), FName("ShieldTraceEnd"));
	}
}

void UShieldTraceNotifyState::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (!MeshComp) return;

	if (ASoulsLikeDemoCharacter* Character = Cast<ASoulsLikeDemoCharacter>(MeshComp->GetOwner()))
	{
		Character->EndWeaponTrace();
	}
}

FString UShieldTraceNotifyState::GetNotifyName_Implementation() const
{
	return TEXT("Shield Trace");
}