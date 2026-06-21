// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ShooterDamageableStaticMeshComponent.generated.h"

class AController;
class UDamageType;

/**
 * Adds optional shooting damage/HP behavior to placed static mesh actors.
 */
UCLASS(ClassGroup=(Shooter), meta=(BlueprintSpawnableComponent))
class FPS_DEMO_API UShooterDamageableStaticMeshComponent : public UActorComponent
{
	GENERATED_BODY()

protected:

	/** If true, this actor loses HP from shooter projectile damage */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shooting Damage")
	bool bCanReceiveShootingDamage = true;

	/** HP assigned when play begins */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Shooting Damage", meta=(ClampMin=0))
	float InitialHP = 100.0f;

	/** Runtime HP remaining */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Shooting Damage")
	float CurrentHP = 0.0f;

	bool bDestroyAnimationActive = false;

	float DestroyAnimationElapsed = 0.0f;

	FVector DestroyAnimationStartScale = FVector::OneVector;

	FVector DestroyAnimationExpandedScale = FVector::OneVector;

	static constexpr float DestroyAnimationExpandDuration = 0.1f;

	static constexpr float DestroyAnimationHoldDuration = 0.1f;

	static constexpr float DestroyAnimationShrinkDuration = 0.3f;

	static constexpr float DestroyAnimationExpandScaleMultiplier = 1.1f;

public:

	UShooterDamageableStaticMeshComponent();

protected:

	virtual void BeginPlay() override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION()
	void HandleTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);

	void StartDestroyAnimation();

public:

	void ApplyShootingDamage(float Damage, AActor* DamageCauser);

	bool CanReceiveShootingDamage() const;

	float GetCurrentHP() const;
};
