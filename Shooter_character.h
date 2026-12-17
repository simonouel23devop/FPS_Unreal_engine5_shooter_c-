// Fill out your copyright notice in the Description page of Project Settings.
		

#pragma once

#include "CoreMinimal.h"
#include "PlayerInterface.h"
#include "GameFramework/Character.h"
#include "ShooterTypes.h"
#include "Shooter_character.generated.h"

class UInputAction;
class UCombatComponent;
class UCameraComponent;
class USpringArmComponent;
class USkeletalMeshComponent;
class AWeapon;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWeaponFirstReplicated, AWeapon*, Weapon);

UCLASS()
class FPS_API AShooter_character : public ACharacter , public IPlayerInterface
{
	GENERATED_BODY()

public:
	AShooter_character();
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void PossessedBy(AController* NewController) override;
	void SetRunning(bool bRunning);
	// player interface
    	virtual FName GetWeaponAttachPoint_Implementation(const FGameplayTag& WeaponType) const override;
    	virtual USkeletalMeshComponent* GetMesh1P_Implementation() const override;
    	virtual USkeletalMeshComponent* GetMesh3P_Implementation() const override;
		virtual void BeginPlay() override;
    	virtual void BeginDestroy() override;
		virtual void WeaponReplicated_Implementation() override;
		virtual AWeapon* GetCurrentWeapon_Implementation() override;
		virtual void OnRep_PlayerState() override; 
		
		// fixing aim rotation up and down.
		UFUNCTION(BlueprintCallable)
		FRotator GetFixedAimRotation() const;

		UPROPERTY(BlueprintReadOnly, Category = "FPS_FABRIK")
		FTransform FABRIK_SocketTransform;
	
	
		UFUNCTION(BlueprintPure, Category = "FPS_Combat")
		bool HasCurrentWeapons() const;
	
	
		UPROPERTY(BlueprintAssignable)
		FWeaponFirstReplicated OnWeaponFirstReplicated;

		UFUNCTION(BlueprintPure)
		bool HasWeaponFirstReplicated() const { return bWeaponFirstReplicated; }
	
	
	
	

protected:	
		UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category= "FPS_Combat");
    	TObjectPtr<UCombatComponent> Combat;

		UFUNCTION(BlueprintImplementableEvent)
		void OnAim(bool bIsAiming);
	
		UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS_Aiming")
		float DefaultFieldOfView;
	
		UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category= "FPS_Camera")
		TObjectPtr<UCameraComponent> FirstPersonCamera;
	
		UPROPERTY(BlueprintReadOnly, Category= "FPS_TurnInPlace")
    	float AO_Yaw;
	
		UPROPERTY(BlueprintReadOnly, Category= "FPS_Strafing")
		float MovementOffsetYaw;
	
		UPROPERTY(BlueprintReadOnly, Category = "FPS_TurnInPlace")
		ETurningInPlace TurningStatus;
	
	
	
	
private:
	// ARMS 1p
	// cycle - reload - fireweapons press/release - aiming press-release
	void Input_CycleWeapon();
	void Input_ReloadWeapon();
	void Input_FireWeapon_Pressed();
	void Input_FireWeapon_Released();
	void Input_Aim_Pressed();
	void Input_Aim_Released();
	
	void CalculateFABRIKSocketTransform();
	void UpdateMovementCameraSway(float DeltaTime);
	
	void CalcuteTurnInPlaceParameters(float DeltaTime);
	
	void TurnInPlace(float DeltaTime);
	
	UFUNCTION()
	void OnRep_IsRunning();

	void ApplyRunningSpeed();

	UPROPERTY(ReplicatedUsing = OnRep_IsRunning)
	bool bIsRunning = false;

	bool bWeaponFirstReplicated;
	
	
	FRotator StartingAimRotation;
	float InterpAO_Yaw;
	FVector CameraBaseRelativeLocation;
	float CameraSwayTime = 0.f;
	float CameraSwayWeight = 0.f;
	
	
	
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USkeletalMeshComponent> Mesh1P;
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USpringArmComponent> SpringArm;
	
	UPROPERTY(EditAnywhere, Category= "FPS_Input");
	TObjectPtr<UInputAction> CycleWeaponAction;
	
	UPROPERTY(EditAnywhere, Category= "FPS_Input");
	TObjectPtr<UInputAction> FireWeaponAction;
	
	UPROPERTY(EditAnywhere, Category= "FPS_Input");
	TObjectPtr<UInputAction> ReloadWeaponAction;
	
	UPROPERTY(EditAnywhere, Category= "FPS_Input");
	TObjectPtr<UInputAction> AimWeaponAction;
};
