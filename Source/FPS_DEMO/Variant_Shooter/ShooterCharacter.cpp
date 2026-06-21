// Copyright Epic Games, Inc. All Rights Reserved.


#include "ShooterCharacter.h"
#include "ShooterWeapon.h"
#include "ShooterProjectile.h"
#include "EnhancedInputComponent.h"
#include "Components/InputComponent.h"
#include "Components/PawnNoiseEmitterComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "Camera/CameraComponent.h"
#include "TimerManager.h"
#include "ShooterPlayerController.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/DamageType.h"
#include "InputCoreTypes.h"
#include "Net/UnrealNetwork.h"

AShooterCharacter::AShooterCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// create the noise emitter component
	PawnNoiseEmitter = CreateDefaultSubobject<UPawnNoiseEmitterComponent>(TEXT("Pawn Noise Emitter"));

	HPTextComponent = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HP Text"));
	HPTextComponent->SetupAttachment(RootComponent);
	HPTextComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
	HPTextComponent->SetHorizontalAlignment(EHTA_Center);
	HPTextComponent->SetVerticalAlignment(EVRTA_TextCenter);
	HPTextComponent->SetTextRenderColor(FColor::White);
	HPTextComponent->SetWorldSize(28.0f);
	HPTextComponent->SetText(FText::GetEmpty());

	// configure movement
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 600.0f, 0.0f);
}

void AShooterCharacter::BeginPlay()
{
	Super::BeginPlay();

	// reset HP to max
	if (HasAuthority())
	{
		CurrentHP = MaxHP;
	}
	UpdateHPText();

	GetCharacterMovement()->MaxWalkSpeed = ShooterWalkSpeed;

	TSubclassOf<AShooterWeapon> WeaponToGrant = StarterWeaponClass;
	if (!WeaponToGrant)
	{
		WeaponToGrant = LoadClass<AShooterWeapon>(nullptr, TEXT("/Game/Variant_Shooter/Blueprints/Pickups/Weapons/BP_ShooterWeapon_Pistol.BP_ShooterWeapon_Pistol_C"));
	}

	if (WeaponToGrant)
	{
		AddWeaponClass(WeaponToGrant);
	}

	// update the HUD
	OnDamaged.Broadcast(1.0f);
}

void AShooterCharacter::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// clear the respawn timer
	GetWorld()->GetTimerManager().ClearTimer(RespawnTimer);
}

void AShooterCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController || !PlayerController->IsLocalPlayerController() || IsDead())
	{
		return;
	}

	const bool bShiftHeld = PlayerController->IsInputKeyDown(EKeys::LeftShift);
	if (bShiftHeld != bIsSprinting)
	{
		if (bShiftHeld)
		{
			DoStartSprint();
		}
		else
		{
			DoEndSprint();
		}
	}
}

void AShooterCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// base class handles move, aim and jump inputs
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Firing
		EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &AShooterCharacter::DoStartFiring);
		EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Completed, this, &AShooterCharacter::DoStopFiring);
	}

	PlayerInputComponent->BindKey(EKeys::Q, IE_Pressed, this, &AShooterCharacter::DoSwitchWeapon);

}

float AShooterCharacter::TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!HasAuthority())
	{
		return 0.0f;
	}

	// ignore if already dead
	if (bIsDead || CurrentHP <= 0.0f || (bImmuneToBulletDamage && Cast<AShooterProjectile>(DamageCauser)))
	{
		return 0.0f;
	}

	// Reduce HP
	CurrentHP -= Damage;

	// Have we depleted HP?
	if (CurrentHP <= 0.0f)
	{
		Die(EventInstigator);
	}

	// update the HUD
	OnDamaged.Broadcast(FMath::Max(0.0f, CurrentHP / MaxHP));
	UpdateHPText();

	return Damage;
}

void AShooterCharacter::FellOutOfWorld(const UDamageType& DmgType)
{
	if (!HasAuthority())
	{
		return;
	}

	if (bIsDead)
	{
		return;
	}

	CurrentHP = 0.0f;
	Die(nullptr);
	OnDamaged.Broadcast(0.0f);
	UpdateHPText();
}

void AShooterCharacter::DoAim(float Yaw, float Pitch)
{
	// only route inputs if the character is not dead
	if (!IsDead())
	{
		Super::DoAim(Yaw, Pitch);
	}
}

void AShooterCharacter::DoMove(float Right, float Forward)
{
	// only route inputs if the character is not dead
	if (!IsDead())
	{
		Super::DoMove(Right, Forward);
	}
}

void AShooterCharacter::DoJumpStart()
{
	// only route inputs if the character is not dead
	if (!IsDead())
	{
		Super::DoJumpStart();
	}
}

void AShooterCharacter::DoJumpEnd()
{
	// only route inputs if the character is not dead
	if (!IsDead())
	{
		Super::DoJumpEnd();
	}
}

void AShooterCharacter::DoStartSprint()
{
	// only route inputs if the character is not dead
	if (!IsDead())
	{
		SetSprintingInternal(true);

		if (!HasAuthority())
		{
			ServerSetSprinting(true);
		}
	}
}

void AShooterCharacter::DoEndSprint()
{
	// only route inputs if the character is not dead
	if (!IsDead())
	{
		SetSprintingInternal(false);

		if (!HasAuthority())
		{
			ServerSetSprinting(false);
		}
	}
}

void AShooterCharacter::DoStartFiring()
{
	// fire the current weapon
	if (!IsDead())
	{
		if (HasAuthority())
		{
			if (CurrentWeapon)
			{
				CurrentWeapon->StartFiring();
			}
		}
		else
		{
			ServerStartFiring();
		}
	}
}

void AShooterCharacter::DoStopFiring()
{
	// stop firing the current weapon
	if (HasAuthority())
	{
		if (CurrentWeapon)
		{
			CurrentWeapon->StopFiring();
		}
	}
	else
	{
		ServerStopFiring();
	}
}

void AShooterCharacter::DoSwitchWeapon()
{
	if (HasAuthority())
	{
		SwitchWeaponInternal();
	}
	else
	{
		ServerSwitchWeapon();
	}
}

void AShooterCharacter::SwitchWeaponInternal()
{
	// ensure we have at least two weapons two switch between
	if (OwnedWeapons.Num() > 1 && !IsDead())
	{
		// deactivate the old weapon
		CurrentWeapon->DeactivateWeapon();

		// find the index of the current weapon in the owned list
		int32 WeaponIndex = OwnedWeapons.Find(CurrentWeapon);

		// is this the last weapon?
		if (WeaponIndex == OwnedWeapons.Num() - 1)
		{
			// loop back to the beginning of the array
			WeaponIndex = 0;
		}
		else {
			// select the next weapon index
			++WeaponIndex;
		}

		// set the new weapon as current
		CurrentWeapon = OwnedWeapons[WeaponIndex];

		// activate the new weapon
		CurrentWeapon->ActivateWeapon(PlayerTag);
	}
}

void AShooterCharacter::AttachWeaponMeshes(AShooterWeapon* Weapon)
{
	const FAttachmentTransformRules AttachmentRule(EAttachmentRule::SnapToTarget, false);

	// attach the weapon actor
	Weapon->AttachToActor(this, AttachmentRule);

	// attach the weapon meshes
	Weapon->GetFirstPersonMesh()->AttachToComponent(GetFirstPersonMesh(), AttachmentRule, FirstPersonWeaponSocket);
	Weapon->GetThirdPersonMesh()->AttachToComponent(GetMesh(), AttachmentRule, ThirdPersonWeaponSocket);
	
}

void AShooterCharacter::PlayFiringMontage(UAnimMontage* Montage)
{
	// stub
}

void AShooterCharacter::AddWeaponRecoil(float Recoil)
{
	// apply the recoil as pitch input
	AddControllerPitchInput(Recoil);
}

void AShooterCharacter::UpdateWeaponHUD(int32 CurrentAmmo, int32 MagazineSize)
{
	OnBulletCountUpdated.Broadcast(MagazineSize, CurrentAmmo);
}

FVector AShooterCharacter::GetWeaponTargetLocation()
{
	// trace ahead from the camera viewpoint
	FHitResult OutHit;

	const FVector Start = GetFirstPersonCameraComponent()->GetComponentLocation();
	const FVector End = Start + (GetFirstPersonCameraComponent()->GetForwardVector() * MaxAimDistance);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	GetWorld()->LineTraceSingleByChannel(OutHit, Start, End, ECC_Visibility, QueryParams);

	// return either the impact point or the trace end
	return OutHit.bBlockingHit ? OutHit.ImpactPoint : OutHit.TraceEnd;
}

void AShooterCharacter::AddWeaponClass(const TSubclassOf<AShooterWeapon>& WeaponClass)
{
	// do we already own this weapon?
	AShooterWeapon* OwnedWeapon = FindWeaponOfType(WeaponClass);

	if (!OwnedWeapon)
	{
		// spawn the new weapon
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.Instigator = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		SpawnParams.TransformScaleMethod = ESpawnActorScaleMethod::MultiplyWithRoot;

		AShooterWeapon* AddedWeapon = GetWorld()->SpawnActor<AShooterWeapon>(WeaponClass, GetActorTransform(), SpawnParams);

		if (AddedWeapon)
		{
			// add the weapon to the owned list
			OwnedWeapons.Add(AddedWeapon);

			// if we have an existing weapon, deactivate it
			if (CurrentWeapon)
			{
				CurrentWeapon->DeactivateWeapon();
			}

			// switch to the new weapon
			CurrentWeapon = AddedWeapon;
			CurrentWeapon->ActivateWeapon(PlayerTag);
		}
	}
}

void AShooterCharacter::OnWeaponActivated(AShooterWeapon* Weapon)
{
	// update the bullet counter
	OnBulletCountUpdated.Broadcast(Weapon->GetMagazineSize(), Weapon->GetBulletCount());

	// set the character mesh AnimInstances
	GetFirstPersonMesh()->SetAnimInstanceClass(Weapon->GetFirstPersonAnimInstanceClass());
	GetMesh()->SetAnimInstanceClass(Weapon->GetThirdPersonAnimInstanceClass());
}

void AShooterCharacter::OnWeaponDeactivated(AShooterWeapon* Weapon)
{
	// unused
}

void AShooterCharacter::OnSemiWeaponRefire()
{
	// unused
}

AShooterWeapon* AShooterCharacter::FindWeaponOfType(TSubclassOf<AShooterWeapon> WeaponClass) const
{
	// check each owned weapon
	for (AShooterWeapon* Weapon : OwnedWeapons)
	{
		if (Weapon->IsA(WeaponClass))
		{
			return Weapon;
		}
	}

	// weapon not found
	return nullptr;

}

void AShooterCharacter::ServerStartFiring_Implementation()
{
	if (CurrentWeapon && !IsDead())
	{
		CurrentWeapon->StartFiring();
	}
}

void AShooterCharacter::ServerStopFiring_Implementation()
{
	if (CurrentWeapon)
	{
		CurrentWeapon->StopFiring();
	}
}

void AShooterCharacter::ServerSwitchWeapon_Implementation()
{
	SwitchWeaponInternal();
}

void AShooterCharacter::ServerSetSprinting_Implementation(bool bNewSprinting)
{
	if (!IsDead())
	{
		SetSprintingInternal(bNewSprinting);
	}
}

void AShooterCharacter::SetSprintingInternal(bool bNewSprinting)
{
	bIsSprinting = bNewSprinting;
	GetCharacterMovement()->MaxWalkSpeed = bIsSprinting ? ShooterSprintSpeed : ShooterWalkSpeed;
}

void AShooterCharacter::UpdateHPText()
{
	if (!HPTextComponent)
	{
		return;
	}

	const int32 DisplayHP = FMath::Max(0, FMath::CeilToInt(CurrentHP));
	HPTextComponent->SetText(FText::Format(
		NSLOCTEXT("Shooter", "CharacterHPFormat", "{0} HP"),
		FText::AsNumber(DisplayHP)));
	HPTextComponent->SetVisibility(DisplayHP > 0);
}

void AShooterCharacter::Die(AController* KillerController)
{
	if (bIsDead)
	{
		return;
	}

	bIsDead = true;
	CurrentHP = 0.0f;
	ForceNetUpdate();

	// deactivate the weapon
	if (IsValid(CurrentWeapon))
	{
		CurrentWeapon->DeactivateWeapon();
	}

	AwardPlayerDeathScore(KillerController);

	// grant the death tag to the character
	Tags.Add(DeathTag);

	ApplyDeathPresentation();

	// schedule character respawn
	GetWorld()->GetTimerManager().SetTimer(RespawnTimer, this, &AShooterCharacter::OnRespawn, RespawnTime, false);
}

void AShooterCharacter::AwardPlayerDeathScore(AController* KillerController)
{
	if (!HasAuthority())
	{
		return;
	}

	if (AShooterPlayerController* KillerPlayerController = Cast<AShooterPlayerController>(KillerController))
	{
		if (KillerPlayerController != GetController())
		{
			KillerPlayerController->AddPlayerKillScore();
			return;
		}
	}

	AShooterPlayerController* VictimPlayerController = Cast<AShooterPlayerController>(GetController());
	if (!VictimPlayerController || !GetWorld())
	{
		return;
	}

	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		AShooterPlayerController* OtherPlayerController = Cast<AShooterPlayerController>(Iterator->Get());
		if (OtherPlayerController && OtherPlayerController != VictimPlayerController)
		{
			OtherPlayerController->AddPlayerKillScore();
			return;
		}
	}
}

void AShooterCharacter::ApplyDeathPresentation()
{
	// stop character movement
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();

	// disable collision
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// disable controls
	DisableInput(nullptr);

	// reset the bullet counter UI
	OnBulletCountUpdated.Broadcast(0, 0);
	UpdateHPText();

	// call the BP handler
	BP_OnDeath();
}

void AShooterCharacter::OnRespawn()
{
	// destroy the character to force the PC to respawn
	Destroy();
}

bool AShooterCharacter::IsDead() const
{
	// the character is dead if their current HP drops to zero
	return bIsDead || CurrentHP <= 0.0f;
}

void AShooterCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AShooterCharacter, MaxHP);
	DOREPLIFETIME(AShooterCharacter, CurrentHP);
	DOREPLIFETIME(AShooterCharacter, bIsDead);
	DOREPLIFETIME(AShooterCharacter, TeamByte);
}

void AShooterCharacter::SetImmuneToBulletDamage(bool bImmune)
{
	bImmuneToBulletDamage = bImmune;
}

bool AShooterCharacter::IsImmuneToBulletDamage() const
{
	return bImmuneToBulletDamage;
}

void AShooterCharacter::SetMaxHP(float NewMaxHP, bool bRefillCurrentHP)
{
	MaxHP = FMath::Max(1.0f, NewMaxHP);

	if (bRefillCurrentHP)
	{
		bIsDead = false;
		CurrentHP = MaxHP;
		OnDamaged.Broadcast(1.0f);
		UpdateHPText();
	}
}

void AShooterCharacter::SetTeam(uint8 Team)
{
	TeamByte = Team;
}

uint8 AShooterCharacter::GetTeam() const
{
	return TeamByte;
}

void AShooterCharacter::OnRep_CurrentHP()
{
	UpdateHPText();

	const float LifePercent = MaxHP > 0.0f ? FMath::Max(0.0f, CurrentHP / MaxHP) : 0.0f;
	OnDamaged.Broadcast(LifePercent);
}

void AShooterCharacter::OnRep_TeamByte()
{
	UpdateHPText();
}

void AShooterCharacter::OnRep_IsDead()
{
	if (bIsDead)
	{
		ApplyDeathPresentation();
	}
	else
	{
		UpdateHPText();
	}
}
