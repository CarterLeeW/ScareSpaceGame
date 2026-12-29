// Copyright Carter Wooton

#include "Interaction/InteractableComponent.h"
#include "Interaction/InteractorComponent.h"
#include "Components/SphereComponent.h"
#include "Kismet/GameplayStatics.h"

UInteractableComponent::UInteractableComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

bool UInteractableComponent::CanInteract(UInteractorComponent* Interactor) const
{
	return IsValid(Interactor);
}

bool UInteractableComponent::BeginInteraction(UInteractorComponent* Interactor)
{
	if (!CanInteract(Interactor))
	{
		return false;
	}
	if (!bCanInteract)
	{
		return false;
	}

	InteractionCounter = FMath::Clamp(InteractionCounter + 1, 0, 255);
	OnInteractionBegins.Broadcast(Interactor);
	return true;
}

void UInteractableComponent::ContinueInteraction(UInteractorComponent* Interactor)
{
}

void UInteractableComponent::EndInteraction(UInteractorComponent* Interactor)
{
	OnInteractionEnds.Broadcast(Interactor);
}

void UInteractableComponent::ProcessInputDelta(FVector2D InputDelta, UInteractorComponent* Interactor)
{
}

void UInteractableComponent::OnThrow(UInteractorComponent* Interactor)
{
}

bool UInteractableComponent::QuickValidateItemInteraction(const FDataTableRowHandle& CollectableItemRow) const
{
	if (!bCanAcceptItem || !bCanInteract || InteractableItem.IsNull())
	{
		return false;
	}
	return InteractableItem == CollectableItemRow;
}

bool UInteractableComponent::TryInteractWithItem(const FDataTableRowHandle& CollectableItemRow, UInteractorComponent* Interactor)
{
	if (!bCanAcceptItem || !bCanInteract)
	{
		return false;
	}
	if (!InteractableItem.IsNull() && CollectableItemRow == InteractableItem)
	{
		OnInteractWithItem.Broadcast(Interactor);
		return true;
	}
	return false;
}

bool UInteractableComponent::IsBoundToMesh(UPrimitiveComponent* HitMesh) const
{
	if (!IsValid(HitMesh))
	{
		return false;
	}

	// 1. Direct attachment check (preferred modular architecture)
	if (GetAttachParent() == HitMesh)
	{
		return true;
	}

	// 2. Hierarchy parent check
	TArray<USceneComponent*, FDefaultAllocator> Parents;
	HitMesh->GetParentComponents(Parents);
	for (USceneComponent* ParentComp : Parents)
	{
		if (ParentComp == GetAttachParent())
		{
			return true;
		}
	}

	return false;
}

UTexture2D* UInteractableComponent::GetInteractionIcon(UInteractorComponent* Interactor) const
{
	return InteractionIcon;
}

void UInteractableComponent::BeginPlay()
{
	Super::BeginPlay();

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

		RangeSphere->OnComponentBeginOverlap.AddDynamic(this, &UInteractableComponent::OnRangeBeginOverlap);
		RangeSphere->OnComponentEndOverlap.AddDynamic(this, &UInteractableComponent::OnRangeEndOverlap);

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

void UInteractableComponent::OnRangeBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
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

void UInteractableComponent::OnRangeEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (APawn* Pawn = Cast<APawn>(OtherActor))
	{
		if (Pawn->IsPlayerControlled())
		{
			SetOutlineEnabled(false);
		}
	}
}

void UInteractableComponent::CacheOwnerMeshes()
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

void UInteractableComponent::SetOutlineEnabled(bool bEnabled)
{
	if (CachedMeshes.Num() == 0)
	{
		CacheOwnerMeshes();
	}

	for (UMeshComponent* Mesh : CachedMeshes)
	{
		if (bGenerateOutline && bCanInteract && IsValid(Mesh))
		{
			Mesh->SetRenderCustomDepth(bEnabled);
		}
		else
		{
			Mesh->SetRenderCustomDepth(false);
		}
	}
}
