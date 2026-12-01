// Fill out your copyright notice in the Description page of Project Settings.


#include "ANS_WeaponTrail.h"

#include "AshenDuel/CoreFramework/Character/ADCharacter.h"
#include "AshenDuel/CoreFramework/Character/Component/WeaponComponent.h"
#include "AshenDuel/Weapon/SwordWeapon.h"
#if WITH_EDITOR
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#endif

void UANS_WeaponTrail::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
                                   const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp || !TrailSystem) return;
    
	if (AADCharacter* Character = Cast<AADCharacter>(MeshComp->GetOwner()))
	{
		if (UWeaponComponent* WeaponComponent = Character->GetWeaponComponent())
		{
			if (ASwordWeapon* SwordWeapon = WeaponComponent->GetWeaponInstance())
			{
				SwordWeapon->ActivateTrail(TrailSystem, SocketName);
			}
		}
		return;
	}

#if WITH_EDITOR
	UWorld* World = MeshComp->GetWorld();
	if (World && World->IsPreviewWorld())
	{
		if (PreviewTrailComp.IsValid())
		{
			PreviewTrailComp->Deactivate();
			PreviewTrailComp.Reset();
		}

		USceneComponent* AttachTarget = nullptr;
		FName TargetSocket = SocketName;

		TArray<USceneComponent*> ChildComponents;
		MeshComp->GetChildrenComponents(true, ChildComponents);
		for (USceneComponent* Child : ChildComponents)
		{
			if (Child && Child->DoesSocketExist(SocketName))
			{
				AttachTarget = Child;
				break;
			}
		}

		if (!AttachTarget)
		{
			AttachTarget = MeshComp;
			TargetSocket = MeshComp->DoesSocketExist(SocketName)
				? SocketName
				: (MeshComp->DoesSocketExist(PreviewFallbackSocketName) ? PreviewFallbackSocketName : NAME_None);
		}

		PreviewTrailComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
			TrailSystem,
			AttachTarget,
			TargetSocket,
			FVector::ZeroVector,
			FRotator::ZeroRotator,
			EAttachLocation::SnapToTarget,
			true
		);
	}
#endif
}

void UANS_WeaponTrail::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp) return;

	if (AADCharacter* Character = Cast<AADCharacter>(MeshComp->GetOwner()))
	{
		if (UWeaponComponent* WeaponComponent = Character->GetWeaponComponent())
		{
			if (ASwordWeapon* SwordWeapon = WeaponComponent->GetWeaponInstance())
			{
				SwordWeapon->DeactivateTrail();
			}
		}
		return;
	}

#if WITH_EDITOR
	if (PreviewTrailComp.IsValid())
	{
		PreviewTrailComp->Deactivate();
		PreviewTrailComp.Reset();
	}
#endif
}
