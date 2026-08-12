#include "PowerWash/Tools/DecorationTool.h"
#include "Camera/CameraComponent.h"
#include "PowerWash/Player/MyCharacter.h"
#include "PowerWash/Gameplay/PlacementGhost.h"
#include "Engine/OverlapResult.h"


ADecorationTool::ADecorationTool()
{
	PrimaryActorTick.bCanEverTick = true; // needs to continuously update the ghost's position/validity while active
}

void ADecorationTool::SelectDecoration(TSubclassOf<AActor> NewDecorationClass, UStaticMesh* PreviewMesh)
{
	SelectedDecorationClass = NewDecorationClass;
	GhostYawOffsetDegrees = 0.f; // fresh selection starts unrotated

	if (!SelectedDecorationClass)
	{
		DestroyGhost();
		return;
	}

	if (!CurrentGhost)
	{
		CurrentGhost = GetWorld()->SpawnActor<APlacementGhost>();
	}

	if (CurrentGhost)
	{
		CurrentGhost->SetGhostVisual(PreviewMesh);
	}
}

void ADecorationTool::OnUnequip()
{
	DestroyGhost();
	SelectedDecorationClass = nullptr;
	CurrentCatalogIndex = INDEX_NONE; // start fresh next time this tool is equipped
	Super::OnUnequip();
}

void ADecorationTool::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateGhost();
}

void ADecorationTool::UpdateGhost()
{
	if (!CurrentGhost || !OwningCharacter) return;

	UCameraComponent* Camera = OwningCharacter->GetFirstPersonCamera();
	if (!Camera)
	{
		CurrentGhost->SetActorHiddenInGame(true);
		return;
	}

	const FVector Start = Camera->GetComponentLocation();
	const FVector End = Start + Camera->GetForwardVector() * PlacementRange;

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(OwningCharacter);
	Params.AddIgnoredActor(this);
	Params.AddIgnoredActor(CurrentGhost);

	if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		CurrentGhost->SetActorHiddenInGame(true);
		return;
	}

	CurrentGhost->SetActorHiddenInGame(false);

	// Align the ghost's "up" to the surface normal, so it sits flush
	// against walls/floors/ceilings rather than always staying upright.
	// If your decorations should ALWAYS stay upright regardless of surface
	// (e.g. potted plants on the ground only), replace this with a fixed
	// world-up rotation instead.
	const FRotator SurfaceRotation = FRotationMatrix::MakeFromZ(Hit.Normal).Rotator();

	// Manual yaw (R / mouse wheel) is applied FIRST, around the ghost's
	// own unrotated up axis, then the surface alignment is applied on top.
	// Composing it in this order (Surface * ManualYaw) means the manual
	// spin always happens around the axis the ghost is actually resting
	// on, no matter what surface it's snapped to - it never introduces
	// pitch or roll of its own, only rotation in that local XY plane.
	const FQuat ManualYawQuat(FVector::UpVector, FMath::DegreesToRadians(GhostYawOffsetDegrees));
	const FQuat FinalRotationQuat = SurfaceRotation.Quaternion() * ManualYawQuat;
	const FRotator SnapRotation = FinalRotationQuat.Rotator();
	CurrentGhost->SetActorLocationAndRotation(Hit.Location, SnapRotation);

	// Validity check: is anything already occupying this spot?
	// Nudge the check center slightly off the surface along its normal so
	// the box isn't half-embedded in whatever we just traced onto (that
	// alone would make every spot read as occupied) - and explicitly
	// ignore the surface actor too, since standing on/against it is
	// expected and only OTHER props should block placement.
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams OverlapParams;
	OverlapParams.AddIgnoredActor(CurrentGhost);
	OverlapParams.AddIgnoredActor(OwningCharacter);
	if (Hit.GetActor())
	{
		OverlapParams.AddIgnoredActor(Hit.GetActor());
	}

	const FVector OverlapCenter = Hit.Location + Hit.Normal * ValidityCheckExtent.Z;

	const bool bOccupied = GetWorld()->OverlapAnyTestByChannel(
		OverlapCenter,
		SnapRotation.Quaternion(),
		ECC_WorldDynamic,
		FCollisionShape::MakeBox(ValidityCheckExtent),
		OverlapParams
	);

	bCurrentPlacementValid = !bOccupied;
	CurrentGhost->SetValid(bCurrentPlacementValid, ValidGhostMaterial, InvalidGhostMaterial);
}

void ADecorationTool::OnUsePressed()
{
	if (!SelectedDecorationClass || !CurrentGhost || CurrentGhost->IsHidden() || !bCurrentPlacementValid)
	{
		return;
	}

	GetWorld()->SpawnActor<AActor>(SelectedDecorationClass, CurrentGhost->GetActorTransform());

	// Deliberately NOT clearing SelectedDecorationClass or destroying the
	// ghost here - stays in placement mode so the player can place several
	// of the same decoration in a row. UI should call SelectDecoration(nullptr, nullptr)
	// to actually exit placement mode.
}

void ADecorationTool::DestroyGhost()
{
	if (CurrentGhost)
	{
		CurrentGhost->Destroy();
		CurrentGhost = nullptr;
	}
}

void ADecorationTool::CycleNext()
{
	if (DecorationCatalog.Num() == 0) return;
	// (+Num) before % handles the INDEX_NONE (-1) starting case cleanly,
	// landing on 0 rather than needing a special first-call branch.
	CurrentCatalogIndex = (CurrentCatalogIndex + 1 + DecorationCatalog.Num()) % DecorationCatalog.Num();
	ApplyCatalogSelection();
}

void ADecorationTool::CyclePrevious()
{
	if (DecorationCatalog.Num() == 0) return;
	CurrentCatalogIndex = (CurrentCatalogIndex - 1 + DecorationCatalog.Num()) % DecorationCatalog.Num();
	ApplyCatalogSelection();
}

bool ADecorationTool::GetCatalogEntry(int32 Index, FDecorationCatalogEntry& OutEntry) const
{
	if (!DecorationCatalog.IsValidIndex(Index)) return false;
	OutEntry = DecorationCatalog[Index];
	return true;
}

void ADecorationTool::ApplyCatalogSelection()
{
	if (DecorationCatalog.IsValidIndex(CurrentCatalogIndex))
	{
		const FDecorationCatalogEntry& Entry = DecorationCatalog[CurrentCatalogIndex];
		SelectDecoration(Entry.DecorationClass, Entry.PreviewMesh);
	}
}

void ADecorationTool::OnRotateInput(float StepDirection, bool bSnapModifierHeld)
{
	if (!CurrentGhost) return; // nothing to rotate outside placement mode

	if (!bSnapModifierHeld)
	{
		GhostYawOffsetDegrees += StepDirection * FreeRotateStepDegrees;
	}
	else
	{
		// Snap to the next multiple of SnapRotateIncrementDegrees in the
		// direction pressed - e.g. from 5 degrees, forward goes to 15,
		// backward goes to 0. If we're already sitting exactly on a
		// multiple, still advance a full increment rather than doing
		// nothing (so repeated snap-presses keep moving the grid).
		const float Increment = SnapRotateIncrementDegrees;
		float Remainder = FMath::Fmod(GhostYawOffsetDegrees, Increment);
		if (Remainder < 0.f) Remainder += Increment;

		if (StepDirection > 0.f)
		{
			const float DeltaToNext = FMath::IsNearlyZero(Remainder) ? Increment : (Increment - Remainder);
			GhostYawOffsetDegrees += DeltaToNext;
		}
		else if (StepDirection < 0.f)
		{
			const float DeltaToPrev = FMath::IsNearlyZero(Remainder) ? Increment : Remainder;
			GhostYawOffsetDegrees -= DeltaToPrev;
		}
	}

	// Keep it in a friendly 0-360 range rather than accumulating an
	// ever-growing float.
	GhostYawOffsetDegrees = FMath::Fmod(GhostYawOffsetDegrees + 360.f, 360.f);
}