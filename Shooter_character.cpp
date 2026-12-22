// simon project


#include "Shooter_character.h"
#include "CombatComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "ShooterTypes.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/KismetMathLibrary.h"

// Sets default values
AShooter_character::AShooter_character()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	GetCharacterMovement()->MaxWalkSpeed = 900.0f;
	JumpMaxCount = 2;

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(FName("SpringArm"));
	SpringArm->SetupAttachment(GetRootComponent());
	SpringArm->TargetArmLength = 0.f;
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 15.f;
	SpringArm->bUsePawnControlRotation = true;

	// camera first person
	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(FName("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(SpringArm);
	FirstPersonCamera->bUsePawnControlRotation = false;

	// arms mesh 1p behind
	Mesh1P = CreateDefaultSubobject<USkeletalMeshComponent>(FName("Mesh1P"));
	Mesh1P->SetupAttachment(FirstPersonCamera);
	Mesh1P->bOnlyOwnerSee = true;
	Mesh1P->bOwnerNoSee = false;
	Mesh1P->bCastDynamicShadow = false;
	Mesh1P->bReceivesDecals = true; // decals like blood
	Mesh1P->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	Mesh1P->PrimaryComponentTick.TickGroup = TG_PrePhysics;
	// visibility to owner and client :
	GetMesh()->bOwnerNoSee = true;
	GetMesh()->bOnlyOwnerSee = false;
	GetMesh()->bReceivesDecals = true;


	Combat = CreateDefaultSubobject<UCombatComponent>("Combat");
	Combat->SetIsReplicated(true);
	
	DefaultFieldOfView = 90.0f; // default field of view when aiming
	TurningStatus = ETurningInPlace::NotTurning;
	
	bWeaponFirstReplicated = false;
}

// Called when the game starts or when spawned
void AShooter_character::BeginPlay()
{
	Super::BeginPlay();
	ApplyRunningSpeed();
	
	FirstPersonCamera->SetFieldOfView(DefaultFieldOfView);
	CameraBaseRelativeLocation = FirstPersonCamera->GetRelativeLocation();
	StartingAimRotation = FRotator(0.f, GetBaseAimRotation().Yaw, 0.f);
	
	
	
	
}

void AShooter_character::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AShooter_character, bIsRunning);
}

void AShooter_character::SetRunning(bool bRunning)
{
	if (bIsRunning == bRunning)
	{
		return;
	}

	bIsRunning = bRunning;
	ApplyRunningSpeed();
	if (HasAuthority())
	{
		ForceNetUpdate();
	}
}

void AShooter_character::OnRep_IsRunning()
{
	ApplyRunningSpeed();
}

void AShooter_character::ApplyRunningSpeed()
{
	GetCharacterMovement()->MaxWalkSpeed = bIsRunning ? 1000.0f : 900.0f;
}

void AShooter_character::BeginDestroy()
{
	Super::BeginDestroy();
	
	if (IsValid(Combat))
	{
		Combat->DestroyInventory();
	}
}

void AShooter_character::WeaponReplicated_Implementation()
{
	if (!bWeaponFirstReplicated)
	{
		bWeaponFirstReplicated = true;
		OnWeaponFirstReplicated.Broadcast(Combat->CurrentWeapon);
	}
}

AWeapon* AShooter_character::GetCurrentWeapon_Implementation()
{
	return Combat->CurrentWeapon;
}

void AShooter_character::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	if (IsValid(Combat))
	{
		Combat->InitializeWeaponWidgets();
	}
}

// Gameplay tag for weapons grip point
FName AShooter_character::GetWeaponAttachPoint_Implementation(const FGameplayTag& WeaponType) const
{
	checkf(Combat->WeaponData, TEXT("No weapon data asset , please fill out bp_shooter_character"));
	return Combat->WeaponData->GripPoints.FindChecked(WeaponType);
	
	
	
}

USkeletalMeshComponent* AShooter_character::GetMesh1P_Implementation() const
{
	return Mesh1P;
}

USkeletalMeshComponent* AShooter_character::GetMesh3P_Implementation() const
{
	return GetMesh();
}

FRotator AShooter_character::GetFixedAimRotation() const
{
	FRotator AimRotation = GetBaseAimRotation();
	if (AimRotation.Pitch > 90.0f && !IsLocallyControlled())
	{
		// Map pitch from [270, 360) to [-90, 0]. fix aim rotation up and down
		const FVector2D InRange(270.0f, 360.0f);
		const FVector2D OutRange(-90.0f, 0.0f);
		AimRotation.Pitch = FMath::GetMappedRangeValueClamped(InRange, OutRange, AimRotation.Pitch);
		
	
	}

	return FRotator(AimRotation.Pitch, AimRotation.Yaw, 0.f);
}

bool AShooter_character::HasCurrentWeapons() const
{
	return IsValid(Combat)&& Combat->CurrentWeapon != nullptr;
}


// Called every frame tick in real time.
void AShooter_character::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	CalculateFABRIKSocketTransform();
	CalcuteTurnInPlaceParameters(DeltaTime);
	UpdateMovementCameraSway(DeltaTime);
	
}

void AShooter_character::UpdateMovementCameraSway(float DeltaTime)
{
	if (!IsLocallyControlled() || !IsValid(FirstPersonCamera))
	{
		return;
	}

	const FVector HorizontalVelocity(GetVelocity().X, GetVelocity().Y, 0.f);
	const bool bIsMoving = HorizontalVelocity.SizeSquared() > FMath::Square(5.f);
	CameraSwayWeight = FMath::FInterpTo(CameraSwayWeight, bIsMoving ? 1.f : 0.f, DeltaTime, 6.f);
	CameraSwayTime += DeltaTime;

	constexpr float SwayAmplitude = 0.5f;
	constexpr float SwayFrequency = 2.f;
	const float LateralOffset = FMath::Sin(CameraSwayTime * SwayFrequency * 2.f * PI) * SwayAmplitude * CameraSwayWeight;
	FirstPersonCamera->SetRelativeLocation(CameraBaseRelativeLocation + FVector(0.f, LateralOffset, 0.f));
}

void AShooter_character::CalculateFABRIKSocketTransform()
{
	if (IsValid(Combat) && IsValid(Combat->CurrentWeapon) && IsValid(Combat->CurrentWeapon->GetMesh3P()))
    	{
    		FABRIK_SocketTransform = Combat->CurrentWeapon->GetMesh3P()->GetSocketTransform(FName("FABRIK_Socket"), RTS_World);
    		FVector OutLocation;
    		FRotator OutRotation;
    		GetMesh()->TransformToBoneSpace(FName("hand_r"), FABRIK_SocketTransform.GetLocation(), FABRIK_SocketTransform.GetRotation().Rotator(), OutLocation, OutRotation);
    		FABRIK_SocketTransform.SetLocation(OutLocation);
    		FABRIK_SocketTransform.SetRotation(OutRotation.Quaternion());
    		
    	}

	
}

void AShooter_character::CalcuteTurnInPlaceParameters(float DeltaTime)
{
	const FVector Velocity = GetVelocity();
	const FVector HorizontalVelocity = FVector(Velocity.X, Velocity.Y, 0.f);
	const float Speed = HorizontalVelocity.Size();
	const bool bIsInAir = GetCharacterMovement()->IsFalling();

	if (Speed == 0.f && !bIsInAir)
	{
		const FRotator CurrentAimRotation(0.f, GetBaseAimRotation().Yaw, 0.f);
		const FRotator DeltaAimRotation = UKismetMathLibrary::NormalizedDeltaRotator(CurrentAimRotation, StartingAimRotation);
		AO_Yaw = DeltaAimRotation.Yaw;

		if (TurningStatus == ETurningInPlace::NotTurning)
		{
			InterpAO_Yaw = AO_Yaw;
		}

		
		
		TurnInPlace(DeltaTime);
	}
	else
	{
		StartingAimRotation = FRotator(0.f, GetBaseAimRotation().Yaw, 0.f);
		AO_Yaw = 0.f;
		InterpAO_Yaw = 0.f;
		const FRotator AimRotation = GetBaseAimRotation();
		const FRotator MovementRotation = UKismetMathLibrary::MakeRotFromX(GetVelocity());
		MovementOffsetYaw = UKismetMathLibrary::NormalizedDeltaRotator(MovementRotation, AimRotation).Yaw;
		TurningStatus = ETurningInPlace::NotTurning;
	}
	
	AO_Yaw *= -1.f;
	
}

void AShooter_character::TurnInPlace(float DeltaTime)
{
	if (AO_Yaw > 90.f)
	{
		TurningStatus = ETurningInPlace::Right;
	}
	else if (AO_Yaw < -90.f)
	{
		TurningStatus = ETurningInPlace::Left;
	}

	if (TurningStatus == ETurningInPlace::NotTurning)
	{
		InterpAO_Yaw = FMath::FInterpTo(InterpAO_Yaw, 0.f, DeltaTime, 4.0f);
		AO_Yaw = InterpAO_Yaw;

		if (FMath::Abs(AO_Yaw) < 5.f)
		{
			AO_Yaw = 0.f;
			InterpAO_Yaw = 0.f;
			StartingAimRotation = FRotator(0.f, GetBaseAimRotation().Yaw, 0.f);
		}
	}
}

// Called to bind functionality to input
void AShooter_character::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	
	UEnhancedInputComponent *ShooterInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
	
	ShooterInputComponent->BindAction(CycleWeaponAction, ETriggerEvent::Started, this, &ThisClass::Input_CycleWeapon);
	ShooterInputComponent->BindAction(FireWeaponAction, ETriggerEvent::Started, this, &ThisClass::Input_FireWeapon_Pressed);
	ShooterInputComponent->BindAction(FireWeaponAction, ETriggerEvent::Completed, this, &AShooter_character::Input_FireWeapon_Released);
	ShooterInputComponent->BindAction(AimWeaponAction, ETriggerEvent::Started, this, &ThisClass::Input_Aim_Pressed);
	ShooterInputComponent->BindAction(AimWeaponAction, ETriggerEvent::Completed, this, &ThisClass::Input_Aim_Released);
	ShooterInputComponent->BindAction(ReloadWeaponAction, ETriggerEvent::Started, this, &ThisClass::Input_ReloadWeapon);

}

void AShooter_character::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	if (IsValid(Combat))
	{
		Combat->SpawnInventory();
	}
	
}

void AShooter_character::Input_CycleWeapon()
{
	if (!Combat)
	{
		return;
	}

	Combat->Initiate_CycleWeapon();
}

void AShooter_character::Input_ReloadWeapon()
{
	if (!Combat)
	{
		return;
	}

	Combat->Initiate_ReloadWeapon();
}

void AShooter_character::Input_FireWeapon_Pressed()
{
	if (!Combat)
	{
		return;
	}

	Combat->Initiate_FireWeapons_Pressed();
}

void AShooter_character::Input_FireWeapon_Released()
{
	if (!Combat)
	{
		return;
	}

	Combat->Initiate_FireWeapons_Released();
}

void AShooter_character::Input_Aim_Pressed()
{
	if (!Combat)
	{
		return;
	}

	Combat->Initiate_Aim_Pressed();
	OnAim(true); // aiming zoom
}

void AShooter_character::Input_Aim_Released()
{
	if (!Combat)
	{
		return;
	}

	Combat->Initiate_Aim_Released();
	OnAim(false); // aiming not zooming
}
