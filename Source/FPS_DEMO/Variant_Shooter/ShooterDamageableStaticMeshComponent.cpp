// Copyright Epic Games, Inc. All Rights Reserved.

#include "ShooterDamageableStaticMeshComponent.h"
#include "ShooterProjectile.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"

UShooterDamageableStaticMeshComponent::UShooterDamageableStaticMeshComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UShooterDamageableStaticMeshComponent::BeginPlay()
{
	Super::BeginPlay();

	CurrentHP = InitialHP;

	if (AActor* Owner = GetOwner())
	{
		Owner->SetReplicates(true);
		Owner->SetReplicateMovement(true);
		Owner->OnTakeAnyDamage.AddDynamic(this, &UShooterDamageableStaticMeshComponent::HandleTakeAnyDamage);
	}
}

void UShooterDamageableStaticMeshComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bDestroyAnimationActive)
	{
		SetComponentTickEnabled(false);
		return;
	}

	AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		SetComponentTickEnabled(false);
		return;
	}

	DestroyAnimationElapsed += DeltaTime;
	constexpr float ShrinkStartTime = DestroyAnimationExpandDuration + DestroyAnimationHoldDuration;
	constexpr float TotalAnimationDuration = ShrinkStartTime + DestroyAnimationShrinkDuration;

	if (DestroyAnimationElapsed < DestroyAnimationExpandDuration)
	{
		const float ExpandAlpha = FMath::Clamp(DestroyAnimationElapsed / DestroyAnimationExpandDuration, 0.0f, 1.0f);
		Owner->SetActorScale3D(FMath::Lerp(DestroyAnimationStartScale, DestroyAnimationExpandedScale, ExpandAlpha));
		return;
	}

	if (DestroyAnimationElapsed < ShrinkStartTime)
	{
		Owner->SetActorScale3D(DestroyAnimationExpandedScale);
		return;
	}

	if (DestroyAnimationElapsed < TotalAnimationDuration)
	{
		const float ShrinkAlpha = FMath::Clamp((DestroyAnimationElapsed - ShrinkStartTime) / DestroyAnimationShrinkDuration, 0.0f, 1.0f);
		Owner->SetActorScale3D(FMath::Lerp(DestroyAnimationExpandedScale, FVector::ZeroVector, ShrinkAlpha));
		return;
	}

	if (IsValid(Owner))
	{
		Owner->Destroy();
	}
}

void UShooterDamageableStaticMeshComponent::HandleTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	if (!Cast<AShooterProjectile>(DamageCauser))
	{
		return;
	}

	ApplyShootingDamage(Damage, DamageCauser);
}

void UShooterDamageableStaticMeshComponent::ApplyShootingDamage(float Damage, AActor* DamageCauser)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	if (!bCanReceiveShootingDamage || Damage <= 0.0f || !Cast<AShooterProjectile>(DamageCauser))
	{
		return;
	}

	AActor* DamagedActor = GetOwner();
	CurrentHP -= Damage;
	if (CurrentHP <= 0.0f && IsValid(DamagedActor))
	{
		StartDestroyAnimation();
	}
}

void UShooterDamageableStaticMeshComponent::StartDestroyAnimation()
{
	if (bDestroyAnimationActive)
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		return;
	}

	bCanReceiveShootingDamage = false;
	bDestroyAnimationActive = true;
	DestroyAnimationElapsed = 0.0f;
	DestroyAnimationStartScale = Owner->GetActorScale3D();
	DestroyAnimationExpandedScale = DestroyAnimationStartScale * DestroyAnimationExpandScaleMultiplier;

	TArray<UPrimitiveComponent*> PrimitiveComponents;
	Owner->GetComponents<UPrimitiveComponent>(PrimitiveComponents);
	for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
	{
		if (PrimitiveComponent)
		{
			PrimitiveComponent->SetSimulatePhysics(false);
			PrimitiveComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}

	SetComponentTickEnabled(true);
}

bool UShooterDamageableStaticMeshComponent::CanReceiveShootingDamage() const
{
	return bCanReceiveShootingDamage;
}

float UShooterDamageableStaticMeshComponent::GetCurrentHP() const
{
	return CurrentHP;
}
