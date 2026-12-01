// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "ANS_WeaponTrail.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;

UCLASS()
class ASHENDUEL_API UANS_WeaponTrail : public UAnimNotifyState
{
	GENERATED_BODY()
	
public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

protected:
	UPROPERTY(EditAnywhere, Category = "Trail")
	TObjectPtr<UNiagaraSystem> TrailSystem;

	UPROPERTY(EditAnywhere, Category = "Trail")
	FName SocketName = TEXT("Trail_Start");

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category = "Trail|Preview")
	FName PreviewFallbackSocketName = TEXT("FX_SlashTail");

	TWeakObjectPtr<UNiagaraComponent> PreviewTrailComp;
#endif
};
