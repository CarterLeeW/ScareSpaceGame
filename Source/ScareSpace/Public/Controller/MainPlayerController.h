// Copyright Carter Wooton

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MainPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
class APlayerCharacter;
struct FInputActionValue;
class UInteractableComponent;
class UInputConfigData;
class UUserWidget;

/**
 * 
 */
UCLASS()
class SCARESPACE_API AMainPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void PlayerTick(float DeltaTime) override;

	/* Begin input actions */

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<UInputAction> JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<UInputAction> MoveAction;

	/** Crouch Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<UInputAction> CrouchAction;

	/** UnCrouch Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<UInputAction> UnCrouchAction;

	/** Sprint Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<UInputAction> SprintAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<UInputAction> LookAction;

	/* End input actions */

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputConfigData* InputConfig;

	UPROPERTY()
	TMap<UInputMappingContext*, int32> ActiveContextSnapshot;

	// Switches between normal and menu input mappings
	UFUNCTION(BlueprintCallable, Category = "Input")
	void SetMenuState(bool bIsMenuOpen, UUserWidget* MenuWidgetInstance);

	bool bIsInMenuState = false;

	// Temporarily disables all input for the player controller
	UFUNCTION(BlueprintCallable, Category = "Input")
	void DisablePlayerInput();
	// Re-enables all input for the player controller
	UFUNCTION(BlueprintCallable, Category = "Input")
	void EnablePlayerInput();

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void LockCameraToLocation(const FVector TargetLocation, bool bAutoStop = true, float Duration = 60.0f, float InterpSpeed = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void LockCameraToActor(AActor* TargetActor, bool bAutoStop = true, float Duration = 60.0f, const FVector Offset = FVector::ZeroVector, float InterpSpeed = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void LockCameraToComponent(USceneComponent* TargetComponent, bool bAutoStop = true, float Duration = 60.0f, const FVector Offset = FVector::ZeroVector, float InterpSpeed = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ReleaseCameraLock();

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/* Begin MappingContexts */
	
	/** Input Mapping Context to be used for simple input */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<UInputMappingContext> InputMappingContext;

	/** Crouched MappingContext */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<UInputMappingContext> CrouchedMappingContext;

	/* End MappingContexts */

	/* Begin Inputs */

	/** Called for jump input using Character::Jump*/
	void Jump();
	void StopJumping();

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

	/** Called for crouching input */
	void CrouchImplementation();
	void UnCrouchImplementation();

	/** Called for sprinting */
	void StartSprinting();
	void StopSprinting();
	bool bIsSprinting;
	float BaseWalkSpeed;
	float BaseWalkSpeedCrouched;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float SprintMultiplier = 2.0f;

	/* End Inputs */

	TObjectPtr<APlayerCharacter> PlayerCharacter;

	// Begin Actor interface
	virtual void BeginPlay() override;
	// End Actor interface

	virtual void SetupInputComponent() override;

private:
	void StartCameraLockTimer(bool bAutoStop, float Duration);
	void UpdateCameraLock();
	bool GetCurrentTargetLocation(FVector& OutLocation) const;

	FTimerHandle CameraLockTimerHandle;
	FTimerHandle CameraLockReleaseTimerHandle;
	
	FVector StaticTargetLocation = FVector::ZeroVector;
	FVector TargetOffset = FVector::ZeroVector;

	TWeakObjectPtr<AActor> TargetActorPtr;
	TWeakObjectPtr<USceneComponent> TargetComponentPtr;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float DefaultLookInterpSpeed = 8.0f;
	float CurrentLookInterpSpeed = 8.0f;

	UPROPERTY(EditAnywhere, Category = "Camera")
	float CameraUpdateInterval = 0.01f;

};
