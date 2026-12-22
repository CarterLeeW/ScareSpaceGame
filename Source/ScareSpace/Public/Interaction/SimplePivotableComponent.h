// Copyright Carter Wooton

#pragma once

#include "CoreMinimal.h"
#include "Interaction/InteractableComponent.h"
#include "SimplePivotableComponent.generated.h"

class UInputMappingContext;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSimplePivotableRestStateChanged, bool, bIsAtRest);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSimplePivotableLockStateChanged, bool, bIsLocked);

UENUM(BlueprintType)
enum class EDragAxis : uint8
{
	Roll,
	Pitch,
	Yaw
};

UCLASS(ClassGroup = (Custom), ClassGroup = (Interaction), meta = (BlueprintSpawnableComponent))
class SCARESPACE_API USimplePivotableComponent : public UInteractableComponent
{
	GENERATED_BODY()

public:
	USimplePivotableComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	virtual bool BeginInteraction(UInteractorComponent* Interactor) override;
	virtual void EndInteraction(UInteractorComponent* Interactor) override;
	virtual bool TryInteractWithItem(const FDataTableRowHandle& CollectableItemRow, UInteractorComponent* Interactor) override;
	virtual void ProcessInputDelta(FVector2D InputDelta, UInteractorComponent* Interactor) override;

	UFUNCTION(BlueprintCallable, Category = "Interaction|Pivotable")
	void OpenPivotableProgrammatically(float TargetAngle = 90.0f, float Speed = 5.0f, bool bBypassLock = false);

	UFUNCTION(BlueprintCallable, Category = "Interaction|Pivotable")
	void ClosePivotableProgrammatically(float Speed = 5.0f);

	UPROPERTY(BlueprintAssignable, Category = "Interaction|Pivotable")
	FOnSimplePivotableRestStateChanged OnSimplePivotableRestStateChanged;

	UPROPERTY(BlueprintReadOnly, Category = "Interaction|Pivotable")
	bool bIsAtRest = true;
	
	/* Locking */
	UPROPERTY(BlueprintAssignable, Category = "Interaction|Pivotable")
	FOnSimplePivotableLockStateChanged OnSimplePivotableLockStateChanged;

	UFUNCTION(BlueprintCallable, Category = "Interaction|Pivot")
	void SetIsLocked(bool bInLocked);

	UPROPERTY(BlueprintReadOnly, Category = "Interaction|Pivotable")
	bool bIsGrabbed = false;

	/* Cosmetics */

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetics")
	TObjectPtr<USoundBase> LockedSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetics")
	TObjectPtr<USoundBase> UnlockSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetics")
	TObjectPtr<USoundBase> OpenSound;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetics")
	TObjectPtr<USoundBase> CloseSound;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cosmetics")
	TObjectPtr<UAudioComponent> AudioComponent;

	UPROPERTY(EditAnywhere, Category = "Setup")
	FName PivotableParentMeshName = "PivotableMesh";

	UPROPERTY(EditAnywhere, Category = "Setup")
	float MaxOpenAngle = 90.0f;

	// Affects which way door swings
	UPROPERTY(EditAnywhere, Category = "Setup")
	bool bReverseDirection = false;

	// If the pivotable mesh has a 90 degree rotation this should be true
	UPROPERTY(EditAnywhere, Category = "Setup")
	bool bUseMeshForwardVector = false;

	// Affects which way the mouse wants to drag the door. 
	UPROPERTY(EditAnywhere, Category = "Setup")
	bool bInvertDragAxis = false;

	UPROPERTY(EditAnywhere, Category = "Setup")
	float ClosedAngleThreshold = 3.0f;

	UPROPERTY(EditAnywhere, Category = "Setup")
	EDragAxis DragAxis = EDragAxis::Yaw;

	UPROPERTY(EditAnywhere, Category = "Setup|Sensitivity")
	float DragSensitivity = 1.5f;

	UPROPERTY(EditAnywhere, Category = "Setup|Input")
	TObjectPtr<UInputMappingContext> PivotingMappingContext = nullptr;

	UPROPERTY(EditAnywhere, Category = "Setup|Input")
	int32 MappingContextPriority = 1;

	/* Locking */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setup|Lock")
	bool bIsLocked = false;

	// Event for cosmetics
	void OnUnlocked();

	UFUNCTION(BlueprintCallable)
	void PlaySound(USoundBase* SoundToPlay);

private:
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> PivotableParentMeshComponent = nullptr;

	FRotator BaseRelativeRotation;
	float CurrentPivotAngle = 0.0f;
	float TargetPivotAngle = 0.0f;
	bool bIsInteractingFromBehind = false;

	bool bIsAnimatingProgrammatically = false;
	float ProgrammaticSpeed = 5.0f;

	void ApplyRotation(float NewAngle);
	void UpdateClosedState();

	void AddPivotingMappingContext(UInteractorComponent* Interactor);
	void RemovePivotingMappingContext(UInteractorComponent* Interactor);
};