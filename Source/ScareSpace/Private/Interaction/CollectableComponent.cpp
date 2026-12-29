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
	AActor* Owner = GetOwner();
	if (!IsValid(Owner))
	{
		return;
	}

	// Center the component on the actor's bounds so the outline sphere is in the right place
	if (USceneComponent* ParentComp = GetAttachParent())
	{
		ParentComp->UpdateBounds();
		SetWorldLocation(ParentComp->Bounds.Origin);
	}
	else
	{
		// Fallback if attached directly as root: center on the actor's overall bounding box
		FVector Origin, BoxExtent;
		Owner->GetActorBounds(false, Origin, BoxExtent);
		SetWorldLocation(Origin);
	}

	CacheOwnerMeshes();

	RangeSphere = NewObject<USphereComponent>(Owner, TEXT("HighlightRangeSphere"));
	if (IsValid(RangeSphere))
	{
		RangeSphere->SetupAttachment(this);
		RangeSphere->SetUsingAbsoluteScale(true); // Prevents scaled-down meshes from shrinking the 2m radius
		RangeSphere->SetRelativeLocation(FVector::ZeroVector);
		RangeSphere->SetSphereRadius(OutlineRadius, false);

		// Ignore all channels (including Visibility & Camera) so interaction line traces pass straight through
		RangeSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		RangeSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
		RangeSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
		RangeSphere->SetGenerateOverlapEvents(true);

		RangeSphere->OnComponentBeginOverlap.AddDynamic(this, &UCollectableComponent::OnRangeBeginOverlap);
		RangeSphere->OnComponentEndOverlap.AddDynamic(this, &UCollectableComponent::OnRangeEndOverlap);

		// Registering runs an initial overlap update; UpdateOverlaps(true) forces a sweep/overlap check immediately
		RangeSphere->RegisterComponent();
		RangeSphere->UpdateOverlaps();

		// Fallback check in case the player was already inside the radius before delegates fired
		TArray<AActor*> OverlappingActors;
		RangeSphere->GetOverlappingActors(OverlappingActors, APawn::StaticClass());
		for (AActor* Actor : OverlappingActors)
		{
			if (APawn* Pawn = Cast<APawn>(Actor))
			{
				if (Pawn->IsPlayerControlled())
				{
					SetOutlineEnabled(true);
					break;
				}
			}
		}
	}
}

void UCollectableComponent::OnRangeBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!bCanInteract)
	{
		return;
	}

	if (APawn* Pawn = Cast<APawn>(OtherActor))
	{
		if (Pawn->IsPlayerControlled())
		{
			SetOutlineEnabled(true);
		}
	}
}

void UCollectableComponent::OnRangeEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (APawn* Pawn = Cast<APawn>(OtherActor))
	{
		if (Pawn->IsPlayerControlled())
		{
			SetOutlineEnabled(false);
		}
	}
}

void UCollectableComponent::CacheOwnerMeshes()
{
	CachedMeshes.Empty();

	AActor* Owner = GetOwner();
	if (!IsValid(Owner)) return;

	// Gets all StaticMeshComponents, SkeletalMeshComponents, etc. on the owning actor
	TArray<UMeshComponent*> OwnerMeshes;
	Owner->GetComponents<UMeshComponent>(OwnerMeshes);
	for (UMeshComponent* Mesh : OwnerMeshes)
	{
		if (IsValid(Mesh))
		{
			CachedMeshes.Add(Mesh);
		}
	}

	// Also grab meshes from any attached ChildActors if item is built from sub-actors
	TArray<AActor*> AttachedActors;
	Owner->GetAttachedActors(AttachedActors, true, true);
	for (AActor* Attached : AttachedActors)
	{
		if (!IsValid(Attached)) continue;

		TArray<UMeshComponent*> ChildMeshes;
		Attached->GetComponents<UMeshComponent>(ChildMeshes);
		for (UMeshComponent* Mesh : ChildMeshes)
		{
			if (IsValid(Mesh))
			{
				CachedMeshes.Add(Mesh);
			}
		}
	}
}

void UCollectableComponent::SetOutlineEnabled(bool bEnabled)
{
	if (CachedMeshes.Num() == 0)
	{
		CacheOwnerMeshes();
	}

	for (UMeshComponent* Mesh : CachedMeshes)
	{
		if (IsValid(Mesh))
		{
			Mesh->SetRenderCustomDepth(bEnabled);
		}
	}
}
