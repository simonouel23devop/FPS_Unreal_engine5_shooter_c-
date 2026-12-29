// simon project fps

#pragma once

#include "CoreMinimal.h"
#include "Weapon.h"
#include "WeaponData.h"
#include "Components/ActorComponent.h"
#include "CombatComponent.generated.h"


class AWeapon;
class UWeaponData;
class UMaterialInstanceDynamic;



DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FReticleChanged, UMaterialInstanceDynamic*, ReticleByMatInst, const FReticleParams&, ReticleParams, bool, CurrentlyTargetingPlayer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FAmmoCounterChanged, UMaterialInstanceDynamic*, AmmoCounterDynMatInst, int32, RoundsCurrent, int32 , RoundsMax);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FRoundFired, int32, RoundsCurrent, int32, RoundsMax);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAimingStatusChanged, bool, bIsAiming);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTargetingPlayerStatusChanged, bool, bIsTargetingPlayer);



UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class FPS_API UCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCombatComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	
	UFUNCTION(BlueprintPure, Category="FPS_Combat")
	static UCombatComponent* FindCombatComponent(const AActor* Actor)
	{
		return IsValid(Actor) ? Actor->FindComponentByClass<UCombatComponent>() : nullptr;
	}


	
	// Cycle to the weapons when switch in the inventory.

	void Initiate_CycleWeapon(); // switch weapons
	void Initiate_FireWeapons_Pressed(); // press triggers mouse
	void Initiate_FireWeapons_Released(); // release triggers mouse
	void Initiate_ReloadWeapon(); // reloading the weapons
	void Initiate_Aim_Pressed(); // aiming press
	void Initiate_Aim_Released(); // aiming release

	UPROPERTY(BlueprintAssignable)
	FReticleChanged OnReticleChanged;

	UPROPERTY(BlueprintAssignable)
	FAmmoCounterChanged OnAmmoCounterChanged;

	UPROPERTY(BlueprintAssignable)
	FRoundFired OnRoundFired;

	UPROPERTY(BlueprintAssignable)
	FAimingStatusChanged OnAimingStatusChanged;

	UPROPERTY(BlueprintAssignable)
	FTargetingPlayerStatusChanged OnTargetingPlayerStatusChanged;
	

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category= "FPS_Weapon")
	TObjectPtr<UWeaponData> WeaponData;

	void Equip(AWeapon* Weapon);
	void SpawnInventory();
	void DestroyInventory();

	UFUNCTION(BlueprintCallable)
	void ToggleAiming();

	UFUNCTION(Server, Reliable)
	void Server_SetAiming(bool bNewAiming);

	UFUNCTION(Server, Reliable)
	void Server_Aim(bool bPressed);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_Aim(bool bPressed);

	UFUNCTION()
	void OnRep_BAiming();

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_BAiming)
	bool bAiming = false;

	UPROPERTY(Transient, BlueprintReadOnly, ReplicatedUsing = OnRep_CurrentWeapon)
	TObjectPtr<AWeapon> CurrentWeapon;
	
	void InitializeWeaponWidgets() const;

protected:

	UPROPERTY(EditDefaultsOnly, Category = "FPS_Weapon")
	float TraceLength;
private:
	bool bhitPlayer;
	bool bHitPlayerLastFrame;
	bool bTriggerPressed;
	FTimerHandle FireTimer;
	void FireTimerFinished();
	
	
	UFUNCTION()
	void OnRep_CurrentWeapon(AWeapon* LastWeapon);

	UPROPERTY(Transient, Replicated)
	TArray<AWeapon*> Inventory;

	UPROPERTY(EditDefaultsOnly, Category= "FPS_Weapon")
	TArray<TSubclassOf<AWeapon>> DefaultWeaponClasses; // not array yet for player inventory


	// spawning player weapons
	AWeapon* SpawnWeapon(TSubclassOf<AWeapon> WeaponClass) const;

	UFUNCTION(Server, Reliable)
	void Server_FireWeapon(const FHitResult& Hit);
	
	void Local_Aim(bool bPressed);
	void LocalFireWeapon();
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_FireWeapon(const FHitResult& Hit, int32 AuthAmmo);
	
};
