// Copyright Carter Wooton

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ItemStructs.h"
#include "QuickInventoryComponent.generated.h"

class UInputMappingContext;
class UInputAction;
class UUserWidget;
class AMainPlayerController;
struct FItemDataInventory;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuickInventoryUpdated, const TArray<FDataTableRowHandle>&, NewItems);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnQuickInventoryItemSelected, FDataTableRowHandle, SelectedItem, int32, Slot);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class SCARESPACE_API UQuickInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UQuickInventoryComponent();

	// Inventory Mapping Context during gameplay
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> InventoryGameplayContext;

	// Select item action
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> SelectInventoryItemAction;

	// Select item function
	UFUNCTION()
	void SelectInventorySlot(const FInputActionValue& Value);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool AddItemToInventory(FDataTableRowHandle CollectableItemRow);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveItemFromInventory(FDataTableRowHandle CollectableItemRow);

	// Returns current set of inventory items
	UFUNCTION(BlueprintPure, Category = "Inventory")
	TArray<FDataTableRowHandle> GetInventoryItems() const { return InventoryItems; }

	// This is the event the widget will bind to in order to update the inventory display
	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnQuickInventoryUpdated OnInventoryUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnQuickInventoryItemSelected OnItemSelected;

	// Helper to let other systems fetch data safely
	// Maybe we can make this a template function in a global library down the road
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool GetItemData(FDataTableRowHandle CollectableItemRow, UPARAM(ref) FItemDataInventory& OutItemData);

	// Item used and we can take it out of the inventory
	void ConsumeItem(FDataTableRowHandle CollectableItemRow);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TArray<FDataTableRowHandle> InventoryItems;

	//This is the main database of all items.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UDataTable> ItemDatabase;

	// Inventory Widget UMG Blueprint asset - must be set in the editor
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> InventoryWidgetClass;

	// Inventory widget instance
	UPROPERTY()
	TObjectPtr<UUserWidget> InventoryWidgetInstance;

	// The controller that owns this component

	UPROPERTY()
	TObjectPtr<AMainPlayerController> ThisController;


};
