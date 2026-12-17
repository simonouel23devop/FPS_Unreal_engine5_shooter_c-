// simon project

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ShooterTypes.h"
#include "Weapon.generated.h"


enum EPhysicalSurface : int;
class UMaterialInstanceDynamic;

UENUM(BlueprintType)
enum class EFireType : uint8
{
	Auto UMETA(DisplayName = "Automatic"),
	SemiAuto UMETA(DisplayName = "SemiAutomatic")
};

UCLASS()
class FPS_API AWeapon : public AActor
{
	GENERATED_BODY()

public:
	AWeapon();
	virtual void OnRep_Instigator() override;
	USkeletalMeshComponent* GetMesh1P() const;
	USkeletalMeshComponent* GetMesh3P() const;
	UMaterialInstanceDynamic* GetReticleDynamicMaterialInstance();
	UMaterialInstanceDynamic* GetAmmoCounterDynamicMaterialInstance();
	
	
	void AttachToOwningPawn() const;
	void WeaponTrace(FHitResult& OutHit, float TraceLength) const;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS_WeaponType");
	FGameplayTag WeaponType;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS_Aiming");
	float AimFieldOfView;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FPS_Trace");
	float TraceRadius;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS_FireType");
	EFireType FireType;

	UPROPERTY(EditDefaultsOnly, Category = "FPSReticle")
	FReticleParams ReticleParams;
	
	
	
	

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FPS_FireType");
	float FireTime;

	UPROPERTY(EditAnywhere, Category = "FPS_Ammo");
	int32 MagCapacity;

	UPROPERTY(EditAnywhere, Category = "FPS_Ammo");
	int32 Ammo;

	UPROPERTY(EditAnywhere, Category = "FPS_Ammo");
	int32 StartingCarriedAmmo;


	void Local_Fire(const FVector& ImpactPoint, const FVector& ImpactNormal,
	                TEnumAsByte<EPhysicalSurface> ImpactSurfaceType, bool bIsFirstPerson);
	void Auth_Fire();
	void Rep_Fire(const int32 AuthAmmo);

	UPROPERTY(EditDefaultsOnly, Category = "FPS_Weapon")
	TObjectPtr<UMaterialInterface> ReticleMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "FPS_Weapon")
	TObjectPtr<UMaterialInterface> AmmoCounterMaterial;

protected:
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintImplementableEvent)
	void FireEffects(const FVector& ImpactPoint, const FVector& ImpactNormal, EPhysicalSurface ImpactSurfaceType,
	                 bool bIsFirstPerson);

	// weapons mesh first person view
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category= "FPS_Weapon")
	TObjectPtr<USkeletalMeshComponent> Mesh1P;

	// Weapons mesh third person view"
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category= "FPS_Weapon")
	TObjectPtr<USkeletalMeshComponent> Mesh3P;

	

private:
	void SetMeshVisibilities(const APawn* OwningPawn) const;

	int32 Sequence;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> DynMatInst_Reticle;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> DynMatInst_AmmoCounter;
	
};



