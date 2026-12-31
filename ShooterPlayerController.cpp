// Fill out your copyright notice in the Description page of Project Settings.

#include "ShooterPlayerController.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Character.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Shooter_character.h"

AShooterPlayerController::AShooterPlayerController()
{
	bReplicates = true;

	static ConstructorHelpers::FObjectFinder<UInputMappingContext> ShooterMappingContextAsset(
		TEXT("/Game/FPS/Input/IMC_Shooter.IMC_Shooter"));
	if (ShooterMappingContextAsset.Succeeded())
	{
		ShooterIMC = ShooterMappingContextAsset.Object;
	}
}

void AShooterPlayerController::BeginPlay() // when begin play
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(
		GetLocalPlayer());
	if (IsValid(Subsystem))
	{
		if (IsValid(ShooterIMC))
		{
			Subsystem->AddMappingContext(ShooterIMC, 0);
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Shooter input mapping context failed to load."));
		}
	}
}

void AShooterPlayerController::SetupInputComponent() // input action component
{
	Super::SetupInputComponent();

	if (!IsLocalController())
	{
		return;
	}

	UEnhancedInputComponent* ShooterInputComponent = CastChecked<UEnhancedInputComponent>(InputComponent);
	ShooterInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ThisClass::Input_Move);
	ShooterInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ThisClass::Input_Look);
	ShooterInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ThisClass::Input_Jump);
	ShooterInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ThisClass::Input_StopJumping);
	ShooterInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &ThisClass::Input_Crouch);
	ShooterInputComponent->BindKey(EKeys::LeftAlt, IE_Pressed, this, &ThisClass::Input_Run);
	ShooterInputComponent->BindKey(EKeys::LeftAlt, IE_Released, this, &ThisClass::Input_StopRunning);
}

void AShooterPlayerController::Input_Run()
{
	if (bRunInputActive)
	{
		return;
	}

	bRunInputActive = true;
	if (AShooter_character* ControlledCharacter = Cast<AShooter_character>(GetCharacter()))
	{
		ControlledCharacter->SetRunning(true);
	}
	Server_SetRunning(true);
}

void AShooterPlayerController::Input_StopRunning()
{
	if (!bRunInputActive)
	{
		return;
	}

	bRunInputActive = false;
	if (AShooter_character* ControlledCharacter = Cast<AShooter_character>(GetCharacter()))
	{
		ControlledCharacter->SetRunning(false);
	}
	Server_SetRunning(false);
}

void AShooterPlayerController::Server_SetRunning_Implementation(bool bRunning)
{
	if (AShooter_character* ControlledCharacter = Cast<AShooter_character>(GetPawn()))
	{
		ControlledCharacter->SetRunning(bRunning);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Cannot change sprint state: possessed pawn is not AShooter_character."));
	}
}

void AShooterPlayerController::Input_Crouch()
{
	ACharacter* ControlledCharacter = GetCharacter();
	if (!IsValid(ControlledCharacter))
	{
		return;
	}

	if (ControlledCharacter->bIsCrouched)
	{
		ControlledCharacter->UnCrouch();
	}
	else
	{
		ControlledCharacter->Crouch();
	}
}

void AShooterPlayerController::Input_Jump()
{
	ACharacter* ControlledCharacter = GetCharacter();
	if (!IsValid(ControlledCharacter))
	{
		return;
	}

	if (ControlledCharacter->bIsCrouched)
	{
		ControlledCharacter->UnCrouch();
	}
	else
	{
		ControlledCharacter->Jump();
	}
}

void AShooterPlayerController::Input_StopJumping()
{
	if (ACharacter* ControlledCharacter = GetCharacter())
	{
		ControlledCharacter->StopJumping();
	}
}

void AShooterPlayerController::Input_Move(const FInputActionValue& InputActionValue)
{
	const FVector2D InputAxisVector = InputActionValue.Get<FVector2D>();
	const FRotator Rotation = GetControlRotation();
	const FRotator YawRotation(0.0f, Rotation.Yaw, 0.0f);

	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->AddMovementInput(ForwardDirection, InputAxisVector.Y);
		ControlledPawn->AddMovementInput(RightDirection, InputAxisVector.X);
	}
}

void AShooterPlayerController::Input_Look(const FInputActionValue& InputActionValue)
{
	const FVector2D InputAxisVector = InputActionValue.Get<FVector2D>();
	AddYawInput(InputAxisVector.X);
	AddPitchInput(InputAxisVector.Y);
}
