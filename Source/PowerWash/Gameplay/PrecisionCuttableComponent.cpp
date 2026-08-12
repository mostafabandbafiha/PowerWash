#include "PowerWash/Gameplay/PrecisionCuttableComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Components/SplineComponent.h"


UPrecisionCuttableComponent::UPrecisionCuttableComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

USplineComponent* UPrecisionCuttableComponent::GetPathSpline() const
{
	USplineComponent* Spline = GetOwner() ? GetOwner()->FindComponentByClass<USplineComponent>() : nullptr;
	if (!Spline)
	{
		UE_LOG(LogTemp, Warning, TEXT("PrecisionCuttableComponent on %s has no sibling Spline Component - add one (a straight 2-point spline is fine for a straight stem)."),
			GetOwner() ? *GetOwner()->GetName() : TEXT("(no owner)"));
	}
	return Spline;
}

FVector UPrecisionCuttableComponent::GetLocationAtHeightFraction(float HeightFraction) const
{
	HeightFraction = FMath::Clamp(HeightFraction, 0.f, 1.f);

	if (USplineComponent* Spline = GetPathSpline())
	{
		// Arc-length parameterized (bUseConstantVelocity=true), so 0-1
		// maps evenly along the spline's real length regardless of how
		// its control points happen to be spaced.
		return Spline->GetLocationAtTime(HeightFraction, ESplineCoordinateSpace::World, true);
	}

	// No spline found (already warned in GetPathSpline) - fall back to
	// the actor's own location so callers still get something sane
	// instead of garbage.
	return GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
}

FVector UPrecisionCuttableComponent::GetTangentAtHeightFraction(float HeightFraction) const
{
	HeightFraction = FMath::Clamp(HeightFraction, 0.f, 1.f);

	if (USplineComponent* Spline = GetPathSpline())
	{
		return Spline->GetDirectionAtTime(HeightFraction, ESplineCoordinateSpace::World);
	}

	return FVector::UpVector;
}

bool UPrecisionCuttableComponent::CanBeCutFurther() const
{
	// -1 (uncut) or any positive index (still room to go shorter) can be
	// cut; only 0, the shortest variant, is a dead end.
	return CurrentVariantIndex != 0;
}

void UPrecisionCuttableComponent::ConfirmCutAtHeight(float HeightFraction)
{
	if (CutVariants.Num() == 0 || !CanBeCutFurther()) return;

	HeightFraction = FMath::Clamp(HeightFraction, 0.f, 1.f);

	// Nearest variant: map 0-1 onto the array index range.
	int32 NewIndex = FMath::RoundToInt(HeightFraction * (CutVariants.Num() - 1));

	// Can't regrow a stem - clamp each subsequent cut to be strictly
	// shorter than whatever's currently applied. The very first cut
	// (CurrentVariantIndex still -1) has no such restriction.
	if (CurrentVariantIndex != INDEX_NONE)
	{
		NewIndex = FMath::Min(NewIndex, CurrentVariantIndex - 1);
	}
	NewIndex = FMath::Max(NewIndex, 0);

	if (UStaticMeshComponent* MeshComp = GetOwner() ? GetOwner()->FindComponentByClass<UStaticMeshComponent>() : nullptr)
	{
		if (CutVariants.IsValidIndex(NewIndex) && CutVariants[NewIndex])
		{
			MeshComp->SetStaticMesh(CutVariants[NewIndex]);
			CurrentVariantIndex = NewIndex;
		}
	}

	OnPrecisionCut.Broadcast();
}