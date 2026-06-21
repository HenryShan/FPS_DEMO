// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "FPS_DEMOCharacter.h"
#include "ShooterWeaponHolder.h"
#include "ShooterCharacter.generated.h"

class AShooterWeapon;
class AShooterProjectile;
class UInputAction;
class UInputComponent;
class UPawnNoiseEmitterComponent;
class UTextRenderComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBulletCountUpdatedDelegate, int32, MagazineSize, int32, Bullets);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDamagedDelegate, float, LifePercent);

/**
 *  A player controllable first person shooter character
 *  Manages a weapon inventory through the IShooterWeaponHolder interface
 *  Manages health and death
 */
UCLASS(abstract)
class FPS_DEMO_API AShooterCharacter : public AFPS_DEMOCharacter, public IShooterWeaponHolder
{
	GENERATED_BODY()
	
	/** AI Noise emitter component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UPawnNoiseEmitterComponent* PawnNoiseEmitter;

	/** Displays current HP above this character's head */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UTextRenderComponent* HPTextComponent;

protected:

	/** Fire weapon input action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* FireAction;

	/** Switch weapon input action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* SwitchWeaponAction;

	/** Name of the first person mesh weapon socket */
	UPROPERTY(EditAnywhere, Category ="Weapons")
	FName FirstPersonWeaponSocket = FName("HandGrip_R");

	/** Name of the third person mesh weapon socket */
	UPROPERTY(EditAnywhere, Category ="Weapons")
	FName ThirdPersonWeaponSocket = FName("HandGrip_R");

	/** Weapon granted automatically when this character enters play */
	UPROPERTY(EditDefaultsOnly, Category ="Weapons")
	TSubclassOf<AShooterWeapon> StarterWeaponClass;

	/** Shooter walk speed used by Lvl_Shooter player characters */
	UPROPERTY(EditDefaultsOnly, Category="Movement", meta = (ClampMin = 0, Units = "cm/s"))
	float ShooterWalkSpeed = 300.0f;

	/** Shooter sprint speed used while Left Shift is held */
	UPROPERTY(EditDefaultsOnly, Category="Movement", meta = (ClampMin = 0, Units = "cm/s"))
	float ShooterSprintSpeed = 600.0f;

	/** Max distance to use for aim traces */
	UPROPERTY(EditAnywhere, Category ="Aim", meta = (ClampMin = 0, ClampMax = 100000, Units = "cm"))
	float MaxAimDistance = 10000.0f;

	/** Max HP this character can have */
	UPROPERTY(EditAnywhere, Replicated, Category="Health")
	float MaxHP = 500.0f;

	/** Current HP remaining to this character */
	UPROPERTY(ReplicatedUsing=OnRep_CurrentHP)
	float CurrentHP = 0.0f;

	/** If true, the server has finalized this character's death. Replicates death presentation to clients. */
	UPROPERTY(ReplicatedUsing=OnRep_IsDead)
	bool bIsDead = false;

	/** If true, this character ignores damage caused by shooter projectiles */
	UPROPERTY(EditAnywhere, Category="Health")
	bool bImmuneToBulletDamage = false;

	/** Team ID for this character*/
	UPROPERTY(EditAnywhere, ReplicatedUsing=OnRep_TeamByte, Category="Team")
	uint8 TeamByte = 0;

	/** Actor tag to grant this character when it dies */
	UPROPERTY(EditAnywhere, Category="Team")
	FName DeathTag = FName("Dead");

	/** Tag to pass to weapons and projectiles to identify their AI perception noise as player-generated */
	UPROPERTY(EditAnywhere, Category="Tags")
	FName PlayerTag = FName("Player");

	/** List of weapons picked up by the character */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AShooterWeapon>> OwnedWeapons;

	/** Weapon currently equipped and ready to shoot with */
	UPROPERTY(Transient)
	TObjectPtr<AShooterWeapon> CurrentWeapon;

	UPROPERTY(EditAnywhere, Category ="Destruction", meta = (ClampMin = 0, ClampMax = 10, Units = "s"))
	float RespawnTime = 5.0f;

	FTimerHandle RespawnTimer;

public:

	/** Bullet count updated delegate */
	FBulletCountUpdatedDelegate OnBulletCountUpdated;

	/** Damaged delegate */
	FDamagedDelegate OnDamaged;

public:

	/** Constructor */
	AShooterCharacter();

protected:

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Gameplay cleanup */
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	/** Per-frame input fallback for sprint keys that may be consumed by Enhanced Input mappings */
	virtual void Tick(float DeltaSeconds) override;

	/** Set up input action bindings */
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;

public:

	/** Handle incoming damage */
	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** Handles KillZ/world-bound death through the same replicated death path as damage. */
	virtual void FellOutOfWorld(const class UDamageType& DmgType) override;

	/** Registers replicated properties. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

public:

	/** Handles aim inputs from either controls or UI interfaces */
	virtual void DoAim(float Yaw, float Pitch) override;

	/** Handles move inputs from either controls or UI interfaces */
	virtual void DoMove(float Right, float Forward)  override;

	/** Handles jump start inputs from either controls or UI interfaces */
	virtual void DoJumpStart()  override;

	/** Handles jump end inputs from either controls or UI interfaces */
	virtual void DoJumpEnd()  override;

	/** Handles sprint start input */
	virtual void DoStartSprint() override;

	/** Handles sprint end input */
	virtual void DoEndSprint() override;

	/** Handles start firing input */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoStartFiring();

	/** Handles stop firing input */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoStopFiring();

	/** Handles switch weapon input */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoSwitchWeapon();

protected:

	/** Requests that the authoritative instance starts this character's weapon. */
	UFUNCTION(Server, Reliable)
	void ServerStartFiring();

	/** Requests that the authoritative instance stops this character's weapon. */
	UFUNCTION(Server, Reliable)
	void ServerStopFiring();

	/** Requests that the authoritative instance switches this character's weapon. */
	UFUNCTION(Server, Reliable)
	void ServerSwitchWeapon();

	/** Requests that the authoritative instance updates this character's sprint state. */
	UFUNCTION(Server, Reliable)
	void ServerSetSprinting(bool bNewSprinting);

	/** Switches to the next weapon on this instance. */
	void SwitchWeaponInternal();

	/** Applies sprint state and matching movement speed. */
	void SetSprintingInternal(bool bNewSprinting);

public:

	//~Begin IShooterWeaponHolder interface

	/** Attaches a weapon's meshes to the owner */
	virtual void AttachWeaponMeshes(AShooterWeapon* Weapon) override;

	/** Plays the firing montage for the weapon */
	virtual void PlayFiringMontage(UAnimMontage* Montage) override;

	/** Applies weapon recoil to the owner */
	virtual void AddWeaponRecoil(float Recoil) override;

	/** Updates the weapon's HUD with the current ammo count */
	virtual void UpdateWeaponHUD(int32 CurrentAmmo, int32 MagazineSize) override;

	/** Calculates and returns the aim location for the weapon */
	virtual FVector GetWeaponTargetLocation() override;

	/** Gives a weapon of this class to the owner */
	virtual void AddWeaponClass(const TSubclassOf<AShooterWeapon>& WeaponClass) override;

	/** Activates the passed weapon */
	virtual void OnWeaponActivated(AShooterWeapon* Weapon) override;

	/** Deactivates the passed weapon */
	virtual void OnWeaponDeactivated(AShooterWeapon* Weapon) override;

	/** Notifies the owner that the weapon cooldown has expired and it's ready to shoot again */
	virtual void OnSemiWeaponRefire() override;

	//~End IShooterWeaponHolder interface

protected:

	/** Returns true if the character already owns a weapon of the given class */
	AShooterWeapon* FindWeaponOfType(TSubclassOf<AShooterWeapon> WeaponClass) const;

	/** Updates the world-space HP text over the character. */
	void UpdateHPText();

	/** Called when this character's HP is depleted */
	void Die(AController* KillerController);

	/** Awards player-kill score to the killer, or to the opposing player if no player killer is available. */
	void AwardPlayerDeathScore(AController* KillerController);

	/** Applies local visuals and controls for a finalized death. */
	void ApplyDeathPresentation();

	/** Called to allow Blueprint code to react to this character's death */
	UFUNCTION(BlueprintImplementableEvent, Category="Shooter", meta = (DisplayName = "On Death"))
	void BP_OnDeath();

	/** Called from the respawn timer to destroy this character and force the PC to respawn */
	void OnRespawn();

	/** Updates visuals and HUD when HP changes over the network. */
	UFUNCTION()
	void OnRep_CurrentHP();

	/** Updates visuals when team changes over the network. */
	UFUNCTION()
	void OnRep_TeamByte();

	/** Updates client-side death presentation after the server finalizes death. */
	UFUNCTION()
	void OnRep_IsDead();

public:

	/** Returns true if the character is dead */
	bool IsDead() const;

	/** Sets whether this character ignores shooter projectile damage */
	void SetImmuneToBulletDamage(bool bImmune);

	/** Returns true if this character ignores shooter projectile damage */
	bool IsImmuneToBulletDamage() const;

	/** Sets max HP and optionally refills current HP to the new value. */
	void SetMaxHP(float NewMaxHP, bool bRefillCurrentHP = true);

	/** Sets the team ID for this character */
	void SetTeam(uint8 Team);

	/** Returns the team ID for this character */
	uint8 GetTeam() const;
};
