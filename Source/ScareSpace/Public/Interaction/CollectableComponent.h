// Copyright Carter Wooton

#pragma once

#include "CoreMinimal.h"
#include "Interaction/InteractableComponent.h"
#include "CollectableComponent.generated.h"

class USphereComponent;

UENUM(BlueprintType)
enum class ECollectableType : uint8
{
	Inventory,
	Journal
};

UCLASS(ClassGroup = (Interaction), meta = (BlueprintSpawnableComponent))
class SCARESPACE_API UCollectableComponent : public UInteractableComponent
{
	GENERATED_BODY()

public:
	UCollectableComponent();

	virtual bool BeginInteraction(UInteractorComponent* Interactor) override;

	UFUNCTION(BlueprintPure)
	FDataTableRowHandle GetItemRow() const { return CollectableItemRow; }

	UFUNCTION(BlueprintPure)
	ECollectableType GetCollectableType() const { return CollectableType; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline")
	float OutlineRadius = 200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline")
	TObjectPtr<UMaterialInstance> OutlineMaterial;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMeshComponent>> CachedMeshes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetics")
	TObjectPtr<USoundBase> CollectionSound;

private:
	UPROPERTY(EditAnywhere, Category = "Collectable")
	FDataTableRowHandle CollectableItemRow;

	UPROPERTY(EditAnywhere, Category = "Collectable")
	ECollectableType CollectableType = ECollectableType::Inventory;

	/* Outline */

	UPROPERTY(Transient)
	TObjectPtr<USphereComponent> RangeSphere;

	UFUNCTION()
	void OnRangeBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnRangeEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	void CacheOwnerMeshes();
	void SetOutlineEnabled(bool bEnabled);
};