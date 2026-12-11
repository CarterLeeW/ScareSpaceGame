// Copyright Carter Wooton


#include "Inventory/QuickInventoryComponent.h"
#include "Interaction/InteractorComponent.h"
#include "GameFramework/Character.h"
#include "Controller/MainPlayerController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Logging/ScareSpaceLogs.h"
#include "Blueprint/UserWidget.h"

UQuickInventoryComponent::UQuickInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

}

void UQuickInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	
	checkf(ItemDatabase, TEXT("ItemDatabase is not set on InventoryComponent of %s"), *GetOwner()->GetName());

	ACharacter* ThisChar = Cast<ACharacter>(GetOwner());
	checkf(ThisChar, TEXT("InventoryComponent must be attached to a Character!"));
	ThisController = Cast<AMainPlayerController>(ThisChar->GetController());
	checkf(ThisController, TEXT("InventoryComponent must be attached to a Character with a Player Controller!"));

	// Bind input actions to the controller
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(ThisController->GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(InventoryGameplayContext, 0);
	}
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(ThisController->InputComponent))
	{
		EnhancedInputComponent->BindAction(SelectInventoryItemAction, ETriggerEvent::Started, this, &UQuickInventoryComponent::SelectInventorySlot);
	}
	// Create the inventory widget
	InventoryWidgetInstance = CreateWidget<UUserWidget>(GetWorld(), InventoryWidgetClass);
	InventoryWidgetInstance->AddToViewport(0);
}

void UQuickInventoryComponent::SelectInventorySlot(const FInputActionValue& Value)
{
	// When 1 is pressed, the input is 1, so we have to minus 1 to get the slot index we want
	const int32 SlotIndex = FMath::RoundToInt(Value.Get<float>() - 1);
	if (InventoryItems.IsValidIndex(SlotIndex))
	{
		FDataTableRowHandle SelectedItem = InventoryItems[SlotIndex];
		OnItemSelected.Broadcast(SelectedItem, SlotIndex);
	}
	else
	{
		UE_LOG(LogInventory, Display, TEXT("Selected slot is not valid"));
	}
}

bool UQuickInventoryComponent::AddItemToInventory(FDataTableRowHandle CollectableItemRow)
{
	// If needed later, can implement an inventory limit with droppable items
	// Currently all items are key items and do not stack
	if (ItemDatabase)
	{
		// does item exist in database?
		if (FItemDataInventory* FoundItem = CollectableItemRow.GetRow<FItemDataInventory>(TEXT("InventoryComponent add item to inventory")))
		{
			// is item not already in our inventory? Should never be false since no duplicates allowed
			if (!InventoryItems.Contains(CollectableItemRow))
			{
				InventoryItems.Add(CollectableItemRow);
				UE_LOG(LogInventory, Display, TEXT("Adding %s to inventory"), *CollectableItemRow.RowName.ToString());
				OnInventoryUpdated.Broadcast(InventoryItems);
				// List inventory items for debugging
				for (const FDataTableRowHandle& InventoryItem : InventoryItems)
				{
					UE_LOG(LogInventory, Display, TEXT("Current Inventory Item: %s"), *InventoryItem.RowName.ToString());
				}
				return true;
			}
			UE_LOG(LogInventory, Warning, TEXT("%s is already in the player's inventory"), *CollectableItemRow.RowName.ToString());
		}
		UE_LOG(LogInventory, Warning, TEXT("Item name: %s does not exist in the database"), *CollectableItemRow.RowName.ToString());
	}
	UE_LOG(LogInventory, Warning, TEXT("Item database is not found on the Inventory Component"));
	return false;
}

bool UQuickInventoryComponent::RemoveItemFromInventory(FDataTableRowHandle CollectableItemRow)
{
	// only remove if item is in inventory
	if (InventoryItems.Contains(CollectableItemRow))
	{
		InventoryItems.Remove(CollectableItemRow);
		UE_LOG(LogInventory, Display, TEXT("Removed %s from inventory"), *CollectableItemRow.RowName.ToString());
		OnInventoryUpdated.Broadcast(InventoryItems);
		// List inventory items for debugging
		for (const FDataTableRowHandle& InventoryItem : InventoryItems)
		{
			UE_LOG(LogInventory, Display, TEXT("Current Inventory Item: %s"), *InventoryItem.RowName.ToString());
		}
		return true;
	}
	else
	{
		UE_LOG(LogInventory, Warning, TEXT("Cannot remove %s from inventory because it is not present"), *CollectableItemRow.RowName.ToString());
	}
	return false;
}

bool UQuickInventoryComponent::GetItemData(FDataTableRowHandle CollectableItemRow, FItemDataInventory& OutItemData)
{
	if (!IsValid(ItemDatabase) || CollectableItemRow.IsNull())
	{
		UE_LOG(LogInventory, Error, TEXT("Cannot get item data"));
		return false;
	}

	// Returns a direct pointer to the Data Table memory row
	if (FItemDataInventory* FoundItem = CollectableItemRow.GetRow<FItemDataInventory>(TEXT("Item Data Lookup")))
	{
		OutItemData = *FoundItem;
		return true;
	}
	UE_LOG(LogInventory, Error, TEXT("Cannot get item data"));
	return false;
}

void UQuickInventoryComponent::ConsumeItem(FDataTableRowHandle CollectableItemRow)
{
	if (!CollectableItemRow.IsNull() && CollectableItemRow.DataTable == ItemDatabase)
	{
		RemoveItemFromInventory(CollectableItemRow);
	}
	else
	{
		UE_LOG(LogInventory, Warning, TEXT("Cannot consume item because it is not in the inventory or does not exist in the database"));
	}
}
