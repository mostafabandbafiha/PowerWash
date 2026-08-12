#include "GrabTool.h"
#include "Camera/CameraComponent.h"
#include "PowerWash/Player/MyCharacter.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "PowerWash/Gameplay/TrashCanComponent.h"
#include "PowerWash/Gameplay/TrashItemComponent.h"
#include "Engine/OverlapResult.h"


AGrabTool::AGrabTool()
{
	PrimaryActorTick.bCanEverTick = true; // needs its own Tick to continuously pull the held object toward HoldPoint, independent of the use button

	PhysicsHandle = CreateDefaultSubobject<UPhysicsHandleComponent>(TEXT("PhysicsHandle"));

	HoldPoint = CreateDefaultSubobject<USceneComponent>(TEXT("HoldPoint"));
	HoldPoint->SetupAttachment(ToolMesh);
}

void AGrabTool::OnUsePressed()
{
	if (bIsHolding)
	{
		Drop();
	}
	else
	{
		TryGrab();
	}
}

void AGrabTool::OnUnequip()
{
	// Don't leave an object floating in the world if the player swaps tools mid-carry.
	if (bIsHolding)
	{
		Drop();
	}

	Super::OnUnequip();
}

void AGrabTool::TryGrab()
{
	if (!OwningCharacter) return;

	UCameraComponent* Camera = OwningCharacter->GetFirstPersonCamera();
	if (!Camera) return;

	const FVector Start = Camera->GetComponentLocation();
	const FVector End = Start + Camera->GetForwardVector() * GrabRange;

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(OwningCharacter);
	Params.AddIgnoredActor(this);

	if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		return;
	}

	UPrimitiveComponent* HitComp = Hit.GetComponent();
	AActor* HitActor = Hit.GetActor();
	if (!HitComp || !HitActor) return;

	UTrashItemComponent* TrashItem = HitActor->FindComponentByClass<UTrashItemComponent>();

	if (TrashItem)
	{
		// TrashItemComponent may have frozen physics after settling - this
		// re-enables it and cancels any pending freeze, so a frozen item on
		// the ground is still grabbable (not just items mid-tumble).
		TrashItem->NotifyGrabbed();
	}
	else if (!HitComp->IsSimulatingPhysics())
	{
		return; // not trash, and not otherwise a physics object - not grabbable
	}

	PhysicsHandle->GrabComponentAtLocationWithRotation(
		HitComp,
		NAME_None,
		HitComp->GetComponentLocation(),
		HitComp->GetComponentRotation()
	);

	bIsHolding = true;
}

void AGrabTool::Drop()
{
	if (!bIsHolding || !PhysicsHandle->GetGrabbedComponent())
	{
		bIsHolding = false;
		return;
	}

	UPrimitiveComponent* GrabbedComp = PhysicsHandle->GetGrabbedComponent();
	AActor* GrabbedActor = GrabbedComp->GetOwner();
	const FVector DropLocation = GrabbedComp->GetComponentLocation();

	// Check for a nearby trash can - sphere overlap at the item's current position.
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams OverlapParams;
	OverlapParams.AddIgnoredActor(GrabbedActor);

	GetWorld()->OverlapMultiByChannel(
		Overlaps,
		DropLocation,
		FQuat::Identity,
		ECC_WorldDynamic,
		FCollisionShape::MakeSphere(60.f), // matches typical TrashCanComponent::DepositRadius - could pass through per-can if needed later
		OverlapParams
	);

	UTrashCanComponent* FoundTrashCan = nullptr;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		if (AActor* OverlapActor = Overlap.GetActor())
		{
			if (UTrashCanComponent* TrashCan = OverlapActor->FindComponentByClass<UTrashCanComponent>())
			{
				FoundTrashCan = TrashCan;
				break;
			}
		}
	}

	PhysicsHandle->ReleaseComponent();

	if (FoundTrashCan && GrabbedComp)
	{
		// "Deposited" instead of just dropped: kill physics/collision and
		// tuck it away, rather than letting it bounce around realistically.
		GrabbedComp->SetSimulatePhysics(false);
		GrabbedComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		GrabbedComp->SetVisibility(false, true);

		FoundTrashCan->NotifyItemDeposited();
	}
	else if (GrabbedActor)
	{
		// Released into the open world - start the settle timer so physics
		// gets frozen once it comes to rest, instead of simulating forever.
		if (UTrashItemComponent* TrashItem = GrabbedActor->FindComponentByClass<UTrashItemComponent>())
		{
			TrashItem->NotifyDropped();
		}
	}

	bIsHolding = false;
}

void AGrabTool::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsHolding || !OwningCharacter) return;

	if (!PhysicsHandle->GetGrabbedComponent()) return;

	const FVector TargetLocation = HoldPoint->GetComponentLocation();
	const FRotator TargetRotation = HoldPoint->GetComponentRotation();
	PhysicsHandle->SetTargetLocationAndRotation(TargetLocation, TargetRotation);
}