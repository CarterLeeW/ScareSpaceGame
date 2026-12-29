// Copyright Carter Wooton

#include "Interaction/CollectableComponent.h"
#include "Interaction/InteractorComponent.h"
//#include "Inventory/InventoryComponent.h"
#include "Inventory/QuickInventoryComponent.h"
#include "Journal/JournalComponent.h"
#include "Logging/ScareSpaceLogs.h"
#include "Components/SphereComponent.h"
#include "Kismet/GameplayStatics.h"

UCollectableComponent::UCollectableComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UCollectableComponent::BeginInteraction(UInteractorComponent* Interactor)
{
	if (!Super::BeginInteraction(Interactor))
	{
		return false;
	}

	bool bSuccessfullyCollected = false;

	// TODO: This component should not have to know what kind of inventory is being used right?
	if (CollectableType == ECollectableType::Inventory)
	{
		if (UQuickInventoryComponent* InventoryComp = Interactor->GetQuickInventoryComponent())
		{
			bSuccessfullyCollected = InventoryComp->AddItemToInventory(CollectableItemRow);
			if (bSuccessfullyCollected)
			{
				UGameplayStatics::PlaySound2D(this, CollectionSound);
				GetOwner()->Destroy();
				return true;
			}
		}
	}
	else if (CollectableType == ECollectableType::Journal)
	{
		if (UJournalComponent* JournalComp = Interactor->GetJournalComponent())
		{
			UGameplayStatics::PlaySound2D(this, CollectionSound);
			bSuccessfullyCollected = JournalComp->AddItemToJournal(CollectableItemRow);
			JournalComp->ReadNote(CollectableItemRow);
			if (CollectableItemRow.GetRow<FItemDataJournal>(TEXT("CollectableComponent add item to journal"))->bCollect && bSuccessfullyCollected)
			{
				GetOwner()->Destroy();
			}
			return true;
		}
	}

	return false;
}

void UCollectableComponent::BeginPlay()
{
	Super::BeginPlay();

}


