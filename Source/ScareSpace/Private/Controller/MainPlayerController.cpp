// Copyright Carter Wooton


#include "Controller/MainPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Character/PlayerCharacter.h"
#include "Camera/CameraComponent.h"
#include "Interaction/InteractableComponent.h"
#include "DrawDebugHelpers.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Controller/InputConfigData.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/KismetMathLibrary.h"

void AMainPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

}

void AMainPlayerController::SetMenuState(bool bIsMenuOpen, UUserWidget* MenuWidgetInstance)
{
	if (!InputConfig)
	{
		return;
	}

	// Re-entrancy Guard: Prevent overwriting snapshot if state is already active
	if (bIsInMenuState == bIsMenuOpen)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (bIsMenuOpen)
		{
			bIsInMenuState = true;
			// 1. Snapshot: Check which gameplay contexts are currently active
			ActiveContextSnapshot.Empty();
			for (UInputMappingContext* IMC : InputConfig->AllGameplayContexts)
			{
				int32 CurrentPriority = 0;
				if (Subsystem->HasMappingContext(IMC, CurrentPriority))
				{
					ActiveContextSnapshot.Add(IMC, CurrentPriority);
				}
			}
			// 2. Wipe all input
			Subsystem->ClearAllMappings();

			// 3. Add Menu Contexts
			for (UInputMappingContext* MenuIMC : InputConfig->MenuContexts)
			{
				Subsystem->AddMappingContext(MenuIMC, 10);
			}
			// 4. Input Mode
			FInputModeGameAndUI Mode;
			Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

			if (MenuWidgetInstance && MenuWidgetInstance->IsFocusable())
			{
				Mode.SetWidgetToFocus(MenuWidgetInstance->TakeWidget());
			}

			SetInputMode(Mode);

			if (MenuWidgetInstance)
			{
				MenuWidgetInstance->SetKeyboardFocus();
			}

			bShowMouseCursor = true;
		}
		else
		{
			bIsInMenuState = false;
			// 1. Wipe Menu input
			Subsystem->ClearAllMappings();

			// 2. Restore only what was active before
			for (const TPair<UInputMappingContext*, int32>& Pair : ActiveContextSnapshot)
			{
				if (Pair.Key)
				{
					Subsystem->AddMappingContext(Pair.Key, Pair.Value);
				}
			}
			ActiveContextSnapshot.Empty();

			// 3. Return to Gameplay
			SetInputMode(FInputModeGameOnly());
			bShowMouseCursor = false;
		}
	}
}

void AMainPlayerController::DisablePlayerInput()
{
	if (!InputConfig)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		ActiveContextSnapshot.Empty();
		for (UInputMappingContext* IMC : InputConfig->AllGameplayContexts)
		{
			int32 CurrentPriority = 0;
			if (Subsystem->HasMappingContext(IMC, CurrentPriority))
			{
				ActiveContextSnapshot.Add(IMC, CurrentPriority);
			}
		}
		Subsystem->ClearAllMappings();
	}
	
}

void AMainPlayerController::EnablePlayerInput()
{
	if (!InputConfig)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		for (const TPair<UInputMappingContext*, int32>& Pair : ActiveContextSnapshot)
		{
			if (Pair.Key)
			{
				Subsystem->AddMappingContext(Pair.Key, Pair.Value);
			}
		}
		ActiveContextSnapshot.Empty();
	}
}

void AMainPlayerController::LockCameraToLocation(const FVector TargetLocation, bool bAutoStop, float Duration, float InterpSpeed)
{
	TargetActorPtr.Reset();
	TargetComponentPtr.Reset();
	TargetOffset = FVector::ZeroVector;
	StaticTargetLocation = TargetLocation;

	InterpSpeed > 0.0f ? CurrentLookInterpSpeed = InterpSpeed : CurrentLookInterpSpeed = DefaultLookInterpSpeed;

	StartCameraLockTimer(bAutoStop, Duration);
}

void AMainPlayerController::LockCameraToActor(AActor* TargetActor, bool bAutoStop, float Duration, const FVector Offset, float InterpSpeed)
{
	if (!IsValid(TargetActor))
	{
		return;
	}

	TargetComponentPtr.Reset();
	TargetActorPtr = TargetActor;
	TargetOffset = Offset;

	InterpSpeed > 0.0f ? CurrentLookInterpSpeed = InterpSpeed : CurrentLookInterpSpeed = DefaultLookInterpSpeed;

	StartCameraLockTimer(bAutoStop, Duration);
}

void AMainPlayerController::LockCameraToComponent(USceneComponent* TargetComponent, bool bAutoStop, float Duration, const FVector Offset, float InterpSpeed)
{
	if (!IsValid(TargetComponent))
	{
		return;
	}

	TargetActorPtr.Reset();
	TargetComponentPtr = TargetComponent;
	TargetOffset = Offset;

	InterpSpeed > 0.0f ? CurrentLookInterpSpeed = InterpSpeed : CurrentLookInterpSpeed = DefaultLookInterpSpeed;

	StartCameraLockTimer(bAutoStop, Duration);
}

void AMainPlayerController::ReleaseCameraLock()
{
	CurrentLookInterpSpeed = DefaultLookInterpSpeed;
	GetWorldTimerManager().ClearTimer(CameraLockTimerHandle);
	GetWorldTimerManager().ClearTimer(CameraLockReleaseTimerHandle);
	TargetActorPtr.Reset();
	TargetComponentPtr.Reset();
	SetIgnoreLookInput(false);
}

void AMainPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(CameraLockTimerHandle);
	GetWorldTimerManager().ClearTimer(CameraLockReleaseTimerHandle);
	Super::EndPlay(EndPlayReason);
}

void AMainPlayerController::Jump()
{
	PlayerCharacter->Jump();
}

void AMainPlayerController::StopJumping()
{
	PlayerCharacter->StopJumping();
}

void AMainPlayerController::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();
	
	PlayerCharacter->AddMovementInput(PlayerCharacter->GetActorForwardVector(), MovementVector.Y);
	PlayerCharacter->AddMovementInput(PlayerCharacter->GetActorRightVector(), MovementVector.X);
}

void AMainPlayerController::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// add yaw and pitch input to controller
	PlayerCharacter->AddControllerYawInput(LookAxisVector.X);
	PlayerCharacter->AddControllerPitchInput(LookAxisVector.Y);
}

void AMainPlayerController::CrouchImplementation()
{
	if (PlayerCharacter->GetCharacterMovement() && PlayerCharacter->CanCrouch())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(CrouchedMappingContext, 1);
			PlayerCharacter->GetCharacterMovement()->bWantsToCrouch = true;
		}
	}
}

void AMainPlayerController::UnCrouchImplementation()
{
	if (PlayerCharacter->GetCharacterMovement())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			Subsystem->RemoveMappingContext(CrouchedMappingContext);
			PlayerCharacter->GetCharacterMovement()->bWantsToCrouch = false;
		}
	}
}

// Start sprinting - would be nice to extend the character movement component but that's too much for now
void AMainPlayerController::StartSprinting()
{
	if (PlayerCharacter->GetCharacterMovement() && !bIsSprinting)
	{
		PlayerCharacter->GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed * 1.7f;
		PlayerCharacter->GetCharacterMovement()->MaxWalkSpeedCrouched = BaseWalkSpeedCrouched * 1.7f;
		bIsSprinting = true;
	}
}

void AMainPlayerController::StopSprinting()
{
	if (PlayerCharacter->GetCharacterMovement())
	{
		PlayerCharacter->GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed;
		PlayerCharacter->GetCharacterMovement()->MaxWalkSpeedCrouched = BaseWalkSpeedCrouched;
		bIsSprinting = false;
	}
}

void AMainPlayerController::BeginPlay()
{
	Super::BeginPlay();
	
	// get the enhanced input subsystem
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		// add the mapping context so we get controls
		Subsystem->AddMappingContext(InputMappingContext, 0);
	}

	PlayerCharacter = Cast<APlayerCharacter>(GetCharacter());
	if (PlayerCharacter && PlayerCharacter->GetCharacterMovement())
	{
		BaseWalkSpeed = PlayerCharacter->GetCharacterMovement()->MaxWalkSpeed;
		BaseWalkSpeedCrouched = PlayerCharacter->GetCharacterMovement()->MaxWalkSpeedCrouched;
	}

	CurrentLookInterpSpeed = DefaultLookInterpSpeed;
}

void AMainPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AMainPlayerController::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AMainPlayerController::StopJumping);

		// Crouching
		EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &AMainPlayerController::CrouchImplementation);
		EnhancedInputComponent->BindAction(UnCrouchAction, ETriggerEvent::Started, this, &AMainPlayerController::UnCrouchImplementation);

		// Sprinting
		EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &AMainPlayerController::StartSprinting);
		EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &AMainPlayerController::StopSprinting);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMainPlayerController::Move);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMainPlayerController::Look);

	}
}

void AMainPlayerController::StartCameraLockTimer(bool bAutoStop, float Duration)
{
	SetIgnoreLookInput(true);

	GetWorldTimerManager().SetTimer(
		CameraLockTimerHandle,
		this,
		&AMainPlayerController::UpdateCameraLock,
		CameraUpdateInterval,
		true
	);
	GetWorldTimerManager().ClearTimer(CameraLockReleaseTimerHandle);
	if (bAutoStop)
	{
		GetWorldTimerManager().SetTimer(
			CameraLockReleaseTimerHandle,
			this,
			&AMainPlayerController::ReleaseCameraLock,
			Duration,
			false
		);
	}
	//else // watchdog timer to prevent lock from being stuck on if the user forgets to call ReleaseCameraLock()
	//{
	//	GetWorldTimerManager().SetTimer(
	//		CameraLockReleaseTimerHandle,
	//		this,
	//		&AMainPlayerController::ReleaseCameraLock,
	//		120.0f,
	//		false
	//	);
	//}
}

void AMainPlayerController::UpdateCameraLock()
{
	FVector TargetLocation;
	if (!GetCurrentTargetLocation(TargetLocation))
	{
		// Target was destroyed while locked; release camera back to player
		ReleaseCameraLock();
		return;
	}

	FVector CameraLocation;
	FRotator CameraRotation;
	GetPlayerViewPoint(CameraLocation, CameraRotation);

	const float DeltaTime = GetWorld()->GetDeltaSeconds();
	const FRotator CurrentRot = GetControlRotation();

	FRotator TargetRot = UKismetMathLibrary::FindLookAtRotation(CameraLocation, TargetLocation);
	TargetRot.Roll = 0.0f;

	SetControlRotation(FMath::RInterpTo(CurrentRot, TargetRot, DeltaTime, CurrentLookInterpSpeed));
}

bool AMainPlayerController::GetCurrentTargetLocation(FVector& OutLocation) const
{
	// Check SceneComponent first
	if (TargetComponentPtr.IsValid())
	{
		OutLocation = TargetComponentPtr->GetComponentLocation() + TargetOffset;
		return true;
	}

	// Check Actor second
	if (TargetActorPtr.IsValid())
	{
		OutLocation = TargetActorPtr->GetActorLocation() + TargetOffset;
		return true;
	}

	// If an actor/component was set but destroyed mid-lock, fail gracefully
	if (TargetComponentPtr.IsStale() || TargetActorPtr.IsStale())
	{
		return false;
	}

	// Fallback to static world coordinates
	OutLocation = StaticTargetLocation;
	return true;
}
