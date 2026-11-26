// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "LockOnComponent.generated.h"


class UAbilitySystemComponent;
class AADCharacter;
class UCameraComponent;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class ASHENDUEL_API ULockOnComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULockOnComponent();
	virtual void PostInitProperties() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
							   FActorComponentTickFunction* ThisTickFunction) override;
	void ToggleLockOn();
	
	FORCEINLINE AActor* GetLockOnTargetActor() const { return LockOnTargetActor; }
	
protected:
	virtual void BeginPlay() override;
	UAbilitySystemComponent* GetOwnerASC();

private:
	TArray<AActor*> FindTargets();
	
	AActor* FindClosestTarget(const TArray<AActor*>& TargetActors);
	
	void LockOn(float DeltaTime);
	void StartLockOn();
	void StopLockOn();
	
protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="LockOn|Var")
	float MinLockOnDist = 800.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="LockOn|Var")
	float LockOnReleaseDist = 1000.0f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="LockOn|Var")
	float LockOnYawSpeed = 12.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="LockOn|Var")
	float LockOnPitchSpeed = 4.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="LockOn|Var")
	float CloseLockOnPitchOffset = -20.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="LockOn|Var")
	float FarLockOnPitchOffset = -24.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="LockOn|Var")
	float MinLockOnPitch = -30.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="LockOn|Var")
	float MaxLockOnPitch = 10.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="LockOn|Var")
	float MinPitchCalcDistance = 250.0f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="LockOn|Var")
	TEnumAsByte<EDrawDebugTrace::Type> DrawDebugType = EDrawDebugTrace::Type::ForDuration;
	
private:
	UPROPERTY()
	TObjectPtr<AActor> LockOnTargetActor;
	
private:
	UPROPERTY()
	TObjectPtr<AADCharacter> OwnerChar;
	
	UPROPERTY()
	TObjectPtr<UCameraComponent> OwnerCamera;
	
	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> OwnerASC;
	
private: // Debug
	UPROPERTY()
	TArray<AActor*> ActorsToIgnore;
	TArray<FHitResult> OutHits;
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	
};
