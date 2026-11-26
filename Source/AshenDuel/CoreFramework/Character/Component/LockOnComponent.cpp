#include "LockOnComponent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AshenDuel/AshenDuel.h"
#include "AshenDuel/ADGameplayTag/GameplayTags.h"
#include "AshenDuel/CoreFramework/Character/ADBossCharacter.h"
#include "AshenDuel/CoreFramework/Character/ADCharacter.h"
#include "AshenDuel/Interface/EnemyHelper.h"
#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"

ULockOnComponent::ULockOnComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(COLLISION_OBJECT_TARGETING));
	ActorsToIgnore.Add(GetOwner());
}

void ULockOnComponent::PostInitProperties()
{
	Super::PostInitProperties();
	
	SetComponentTickEnabled(false);
}

void ULockOnComponent::BeginPlay()
{
	Super::BeginPlay();
	
	OwnerChar = Cast<AADCharacter>(GetOwner());
	OwnerCamera = OwnerChar->GetCameraComponent();
}

UAbilitySystemComponent* ULockOnComponent::GetOwnerASC()
{
	if (!IsValid(OwnerASC))
	{
		OwnerASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner());
	}
	return OwnerASC;
}

void ULockOnComponent::TickComponent(float DeltaTime, ELevelTick TickType,
									 FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	
	if (!LockOnTargetActor)
	{
		StopLockOn();
		return;
	}
	
	if (GetOwnerASC())
	{
		if (OwnerASC->HasMatchingGameplayTag(GameplayTags::State::Death))
		{
			StopLockOn();
			return;
		}
	}
	
	if (IEnemyHelper* EnemyHelper = Cast<IEnemyHelper>(LockOnTargetActor))
	{
		if (!EnemyHelper->CanBeTargeted())
		{
			StopLockOn();
			return;
		}
	}
	
	const float Dist = FVector::Distance(OwnerChar->GetActorLocation(), LockOnTargetActor->GetActorLocation());
	
	if (Dist > LockOnReleaseDist)
	{
		StopLockOn();
	}
	else
	{
		LockOn(DeltaTime);
	}
}

void ULockOnComponent::ToggleLockOn()
{
	if (!OwnerASC) GetOwnerASC();
	
	if (OwnerASC && OwnerASC->HasMatchingGameplayTag(GameplayTags::State::LockOn))
	{
		StopLockOn();
	}
	else
	{
		StartLockOn();
	}
}

TArray<AActor*> ULockOnComponent::FindTargets()
{
	TArray<AActor*> TargetingActors;
	
	const FVector Start = OwnerChar->GetActorLocation();
	const FVector End = Start;
	
	const bool bHit = UKismetSystemLibrary::SphereTraceMultiForObjects(
		GetOwner(),
		Start,
		End,
		MinLockOnDist,
		ObjectTypes,
		false,
		ActorsToIgnore,
		DrawDebugType,
		OutHits,
		true
		);
	
	if (bHit)
	{
		for (const FHitResult& HitResult : OutHits)
		{
			AActor* HitActor = HitResult.GetActor();
			TargetingActors.Add(HitActor);
		}
	}
	
	return TargetingActors;
}

AActor* ULockOnComponent::FindClosestTarget(const TArray<AActor*>& TargetActors)
{
	float TargetDotCompareValue = 0.f;
	AActor* ClosestTargetActor = nullptr;
	FHitResult OutHit;
	
	for (AActor* TargetActor : TargetActors)
	{
		AADBossCharacter* BossChar = Cast<AADBossCharacter>(TargetActor);
		if (!BossChar) continue;
		
		const FVector Start = OwnerCamera->GetComponentLocation();
		const FVector End = BossChar->GetTargetingSphereComponent()->GetComponentLocation();
		
		const bool bHit = UKismetSystemLibrary::LineTraceSingle(
			GetOwner(),
			Start,
			End,
			UEngineTypes::ConvertToTraceType(ECC_Visibility),
			false,
			ActorsToIgnore,
			DrawDebugType,
			OutHit,
			true);
       
		if (bHit)
		{
			AActor* HitActor = OutHit.GetActor();

			const FRotator LookAtRotation = UKismetMathLibrary::FindLookAtRotation(OwnerChar->GetActorLocation(), HitActor->GetActorLocation());
			float CheckValue = FVector::DotProduct(OwnerCamera->GetForwardVector(), LookAtRotation.Vector());
			
			if (CheckValue > TargetDotCompareValue)
			{
				TargetDotCompareValue = CheckValue;
				ClosestTargetActor = HitActor;
			}
		}
	}
    
	return ClosestTargetActor;
}

void ULockOnComponent::LockOn(float DeltaTime)
{
	if (!OwnerChar || !OwnerChar->GetController() || !LockOnTargetActor) return;

	const FRotator CurrentControlRotation = OwnerChar->GetControlRotation();

	const FVector TargetActorLocation = LockOnTargetActor->GetActorLocation();
	FVector TargetLocation = TargetActorLocation;
	if (const AADBossCharacter* BossChar = Cast<AADBossCharacter>(LockOnTargetActor))
	{
		if (const USphereComponent* TargetSphere = BossChar->GetTargetingSphereComponent())
		{
			TargetLocation = TargetSphere->GetComponentLocation();
		}
	}

	const FVector OwnerLocation = OwnerChar->GetActorLocation();
	const FVector CameraLocation = OwnerCamera ? OwnerCamera->GetComponentLocation() : OwnerLocation;

	// Yaw는 카메라 위치 기준으로 계산해 초근접 시 180도 급회전 방지
	const FVector YawOrigin = (FVector::DistSquared2D(CameraLocation, TargetLocation) > FMath::Square(50.0f))
		? CameraLocation
		: OwnerLocation;
	const FRotator TargetYawRot = UKismetMathLibrary::FindLookAtRotation(YawOrigin, TargetLocation);

	// Pitch는 액터 중심 높이 기준 + 최소 수평 거리 보정으로 살짝 위에서 안정적으로 내려다보도록 계산
	const float Dist2D = FVector::Dist2D(OwnerLocation, TargetLocation);
	const float EffectiveDist2D = FMath::Max(Dist2D, MinPitchCalcDistance);
	const float DeltaZ = TargetActorLocation.Z - OwnerLocation.Z;
	const float BasePitch = FMath::RadiansToDegrees(FMath::Atan2(DeltaZ, EffectiveDist2D));

	const float DistancePitchOffset = FMath::GetMappedRangeValueClamped(
		FVector2D(150.0f, 600.0f),
		FVector2D(CloseLockOnPitchOffset, FarLockOnPitchOffset),
		Dist2D
	);
	const float DesiredPitch = FMath::Clamp(BasePitch + DistancePitchOffset, MinLockOnPitch, MaxLockOnPitch);

	const float NewYaw = FMath::RInterpTo(
		FRotator(0.f, CurrentControlRotation.Yaw, 0.f),
		FRotator(0.f, TargetYawRot.Yaw, 0.f),
		DeltaTime,
		LockOnYawSpeed
	).Yaw;

	const float NewPitch = FMath::FInterpTo(
		FRotator::NormalizeAxis(CurrentControlRotation.Pitch),
		DesiredPitch,
		DeltaTime,
		LockOnPitchSpeed
	);

	OwnerChar->GetController()->SetControlRotation(FRotator(NewPitch, NewYaw, CurrentControlRotation.Roll));
	OwnerChar->SetLockOnState(true);
}

void ULockOnComponent::StartLockOn()
{
	TArray<AActor*> TargetingActors = FindTargets();
	if (TargetingActors.IsEmpty()) return;
	
	AActor* ClosestTargetActor = FindClosestTarget(TargetingActors);
	if (!ClosestTargetActor) return;

	LockOnTargetActor = ClosestTargetActor;
	if (IEnemyHelper* Targeting = Cast<IEnemyHelper>(LockOnTargetActor))
	{
		Targeting->OnTargeted(true);
	}
	
	OwnerASC->AddLooseGameplayTag(GameplayTags::State::LockOn);
	
	OwnerChar->GetCharacterMovement()->bOrientRotationToMovement = false;
	OwnerChar->GetCharacterMovement()->bUseControllerDesiredRotation = true;
	
	SetComponentTickEnabled(true);
}

void ULockOnComponent::StopLockOn()
{
	SetComponentTickEnabled(false);
	
	if (IEnemyHelper* Targeting = Cast<IEnemyHelper>(LockOnTargetActor))
	{
		Targeting->OnTargeted(false);
	}
	LockOnTargetActor = nullptr;
	
	OwnerChar->GetCharacterMovement()->bOrientRotationToMovement = true;
	OwnerChar->GetCharacterMovement()->bUseControllerDesiredRotation = false;
	
	if (GetOwnerASC())
	{
		OwnerASC->RemoveLooseGameplayTag(GameplayTags::State::LockOn);
		OwnerChar->SetLockOnState(false);
	}
}
