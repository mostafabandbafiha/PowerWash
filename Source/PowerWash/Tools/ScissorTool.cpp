#include "PowerWash/Tools/ScissorTool.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DecalComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "PowerWash/Player/MyCharacter.h"
#include "PowerWash/Gameplay/PrecisionCuttableComponent.h"


AScissorTool::AScissorTool()
{
	PrimaryActorTick.bCanEverTick = true;

	CutMarkerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CutMarkerMesh"));
	CutMarkerMesh->SetupAttachment(ToolRoot);
	CutMarkerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CutMarkerMesh->SetVisibility(false);

	CutMarkerDecal = CreateDefaultSubobject<UDecalComponent>(TEXT("CutMarkerDecal"));
	CutMarkerDecal->SetupAttachment(ToolRoot);
	CutMarkerDecal->SetVisibility(false);
	CutMarkerDecal->DecalSize = CutMarkerDecalSize;
}

void AScissorTool::BeginPlay()
{
	Super::BeginPlay();

	// Material is a separate exposed property (not the decal's own default
	// material sub-object), so it has to be applied explicitly at runtime.
	if (CutMarkerDecal && CutMarkerDecalMaterial)
	{
		CutMarkerDecal->SetDecalMaterial(CutMarkerDecalMaterial);
	}
}

void AScissorTool::OnUsePressed()
{
	if (!bIsFocused)
	{
		TryStartFocus();
	}
	else
	{
		ConfirmAndExitFocus();
	}
}

void AScissorTool::TryStartFocus()
{
	if (!OwningCharacter) return;

	UCameraComponent* Camera = OwningCharacter->GetFirstPersonCamera();
	if (!Camera) return;

	const FVector Start = Camera->GetComponentLocation();
	const FVector End = Start + Camera->GetForwardVector() * DetectRange;

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(OwningCharacter);
	Params.AddIgnoredActor(this);

	if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params) || !Hit.GetActor())
	{
		return;
	}

	UPrecisionCuttableComponent* Plant = Hit.GetActor()->FindComponentByClass<UPrecisionCuttableComponent>();
	if (!Plant || !Plant->CanBeCutFurther()) return;

	FocusedPlant = Plant;
	CurrentHeightFraction = 0.5f; // start the marker in the middle of the stem

	// Aim at the middle of the stem (not just the base) so the whole
	// cuttable range is nicely in frame, not just its bottom point. Uses
	// the same curve-aware lookup as the marker itself, so the camera
	// frames the actual midpoint of a twisted stem too, not empty space
	// off to the side of it.
	const FVector FocusTarget = Plant->GetLocationAtHeightFraction(0.5f);

	// Dolly in along the SAME line the player's own camera is already
	// looking from, rather than jumping to some fixed offset - this is
	// what makes it read as a zoom instead of a camera cut to elsewhere.
	// If the player is standing almost exactly on top of the plant (rare,
	// but possible), that direction degenerates to near-zero length, so
	// fall back to just backing up along the camera's current facing.
	FVector DirectionFromTarget = (Camera->GetComponentLocation() - FocusTarget).GetSafeNormal();
	if (DirectionFromTarget.IsNearlyZero())
	{
		DirectionFromTarget = -Camera->GetForwardVector();
	}

	const FVector CameraLocation = FocusTarget + DirectionFromTarget * FocusDistance;
	const FRotator CameraRotation = (FocusTarget - CameraLocation).Rotation();

	FActorSpawnParameters SpawnParams;
	FocusCameraActor = GetWorld()->SpawnActor<ACameraActor>(CameraLocation, CameraRotation, SpawnParams);

	if (APlayerController* PC = Cast<APlayerController>(OwningCharacter->GetController()))
	{
		PC->SetViewTargetWithBlend(FocusCameraActor, CameraBlendTime, VTBlend_Cubic);
	}

	OwningCharacter->SetInputLocked(true);
	CutMarkerMesh->SetVisibility(true);
	CutMarkerDecal->SetVisibility(true);
	bIsFocused = true;
}

void AScissorTool::OnLookInputWhileLocked(const FVector2D& LookDelta)
{
	if (!bIsFocused) return;

	// Mouse Y moves the marker up/down the stem. Negated so moving the
	// mouse UP (negative Y in Unreal's input convention) moves the marker
	// toward the top of the stem - flip the sign here if it feels backwards.
	CurrentHeightFraction = FMath::Clamp(CurrentHeightFraction - (LookDelta.Y * DragSpeed), 0.f, 1.f);
}

void AScissorTool::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsFocused)
	{
		UpdateMarkerTransform();
	}
}

void AScissorTool::UpdateMarkerTransform()
{
	if (!FocusedPlant) return;

	const FVector MarkerLocation = FocusedPlant->GetLocationAtHeightFraction(CurrentHeightFraction);

	if (CutMarkerMesh)
	{
		CutMarkerMesh->SetWorldLocation(MarkerLocation);
	}

	UpdateCutMarkerDecal(MarkerLocation);
}

void AScissorTool::UpdateCutMarkerDecal(const FVector& MarkerLocation)
{
	if (!CutMarkerDecal || !FocusCameraActor || !FocusedPlant) return;

	// Naively projecting straight from the camera stretches badly on a
	// curved stem: wherever the tangent swings toward the camera's view
	// direction, the decal ends up shooting nearly ALONG the surface
	// (a grazing angle) instead of INTO it, smearing the footprint out.
	// Fix: strip out whatever part of the camera direction points along
	// the stem's own tangent, so the projection is always perpendicular
	// to the local stem axis - i.e. it always punches straight into the
	// cross-section, however the stem happens to be curving at that point.
	const FVector Tangent = FocusedPlant->GetTangentAtHeightFraction(CurrentHeightFraction).GetSafeNormal();
	const FVector CameraDir = FocusCameraActor->GetActorForwardVector();

	FVector ProjectionDir = (CameraDir - Tangent * FVector::DotProduct(CameraDir, Tangent)).GetSafeNormal();
	if (ProjectionDir.IsNearlyZero())
	{
		// Only degenerates if the camera is looking almost exactly along
		// the stem's own length, which shouldn't happen given how the
		// focus camera is framed - but fall back safely just in case.
		ProjectionDir = CameraDir;
	}

	// MakeFromXZ pins local X (projection/forward) to exactly ProjectionDir
	// and orients local Z (the decal box's "band height" axis, i.e.
	// CutMarkerDecalSize.Z) to match the stem's tangent as closely as
	// possible - this is the roll fix, keeping the highlighted band
	// running along the stem's actual direction instead of whatever
	// arbitrary roll a plain Rotator-from-vector would produce.
	const FRotator DecalRotation = FRotationMatrix::MakeFromXZ(ProjectionDir, Tangent).Rotator();

	// The decal box is centered on its own transform and extends
	// +/-DecalSize in each local axis, so placing it directly at the
	// marker location and sizing X generously guarantees the box actually
	// straddles the surface (half in front, half behind) no matter the
	// stem's exact radius.
	CutMarkerDecal->SetWorldLocation(MarkerLocation);
	CutMarkerDecal->SetWorldRotation(DecalRotation);

	// Let the plant override the decal size if it defined one (thicker or
	// thinner stem than the tool's shared default was tuned for).
	const FVector EffectiveSize = FocusedPlant->CutMarkerDecalSizeOverride.IsNearlyZero()
		? CutMarkerDecalSize
		: FocusedPlant->CutMarkerDecalSizeOverride;

	CutMarkerDecal->DecalSize = EffectiveSize;
	CutMarkerDecal->MarkRenderStateDirty(); // DecalSize alone doesn't trigger a re-render
}

void AScissorTool::ConfirmAndExitFocus()
{
	if (FocusedPlant)
	{
		FocusedPlant->ConfirmCutAtHeight(CurrentHeightFraction);
	}

	ExitFocus();
}

void AScissorTool::ExitFocus()
{
	if (OwningCharacter)
	{
		if (APlayerController* PC = Cast<APlayerController>(OwningCharacter->GetController()))
		{
			PC->SetViewTargetWithBlend(OwningCharacter, CameraBlendTime, VTBlend_Cubic);
		}

		OwningCharacter->SetInputLocked(false);
	}

	if (FocusCameraActor)
	{
		FocusCameraActor->Destroy();
		FocusCameraActor = nullptr;
	}

	if (CutMarkerMesh)
	{
		CutMarkerMesh->SetVisibility(false);
	}

	if (CutMarkerDecal)
	{
		CutMarkerDecal->SetVisibility(false);
	}

	FocusedPlant = nullptr;
	bIsFocused = false;
}

void AScissorTool::OnUnequip()
{
	// Don't leave the player stuck in focus mode if they switch tools mid-cut.
	if (bIsFocused)
	{
		ExitFocus();
	}

	Super::OnUnequip();
}