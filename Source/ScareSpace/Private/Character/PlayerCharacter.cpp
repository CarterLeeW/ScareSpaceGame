// Copyright Carter Wooton


#include "Character/PlayerCharacter.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interaction/InteractorComponent.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "Inventory/QuickInventoryComponent.h"
#include "Journal/JournalComponent.h"
#include "Gameplay/SimpleFlashlightComponent.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
APlayerCharacter::APlayerCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);

	// Create a CameraComponent	
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCameraComponent->SetupAttachment(GetCapsuleComponent());
	FirstPersonCameraComponent->SetRelativeLocation(FVector(-10.f, 0.f, 60.f)); // Position the camera
	FirstPersonCameraComponent->bUsePawnControlRotation = true;

	// Create a mesh component that will be used when being viewed from a '1st person' view (when controlling this pawn)
	Mesh1P = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CharacterMesh1P"));
	Mesh1P->SetOnlyOwnerSee(true);
	Mesh1P->SetupAttachment(FirstPersonCameraComponent);
	Mesh1P->bCastDynamicShadow = false;
	Mesh1P->CastShadow = false;
	//Mesh1P->SetRelativeRotation(FRotator(0.9f, -19.19f, 5.2f));
	Mesh1P->SetRelativeLocation(FVector(-30.f, 0.f, -150.f));

	// Interactor Component
	InteractorComponent = CreateDefaultSubobject<UInteractorComponent>(TEXT("InteractorComponent"));
	InteractorComponent->SetupAttachment(FirstPersonCameraComponent);

	// Flashlight Component
	FlashlightComponent = CreateDefaultSubobject<USimpleFlashlightComponent>(TEXT("FlashlightComponent"));
	FlashlightComponent->SetupAttachment(FirstPersonCameraComponent);

	// Physics Handle Component
	PhysicsHandleComponent = CreateDefaultSubobject<UPhysicsHandleComponent>(TEXT("PhysicsHandleComponent"));

	// Inventory Component
	//InventoryComponent = CreateDefaultSubobject<UInventoryComponent>(TEXT("InventoryComponent"));
	InventoryComponent = CreateDefaultSubobject<UQuickInventoryComponent>(TEXT("InventoryComponent"));

	// Journal Component
	JournalComponent = CreateDefaultSubobject<UJournalComponent>(TEXT("JournalComponent"));
}

// Called when the game starts or when spawned
void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	
}

void APlayerCharacter::PlayFootstepSound()
{
	if (!bFootstepsEnabled || !FootstepMetaSound)
	{
		return;
	}

	FHitResult HitResult;
	const FVector Start = GetActorLocation();
	const FVector End = Start - FVector(0.f, 0.f, 200.f);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	QueryParams.bReturnPhysicalMaterial = true;

	if (GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, QueryParams))
	{
		// SurfaceType_Default = 0, SurfaceType1 = 1, SurfaceType2 = 2, etc.
		const int32 SurfaceIndex = static_cast<int32>(UGameplayStatics::GetSurfaceType(HitResult));

		// Spawn paused so the parameter is set before On Play fires
		if (UAudioComponent* AudioComp = UGameplayStatics::SpawnSoundAtLocation(
			this,
			FootstepMetaSound,
			HitResult.ImpactPoint,
			FRotator::ZeroRotator,
			1.0f,
			1.0f,
			0.0f,
			nullptr,
			nullptr,
			true // bAutoDestroy
		))
		{
			AudioComp->SetIntParameter(FName("SurfaceIndex"), SurfaceIndex);
			AudioComp->Play();
		}
	}
}
