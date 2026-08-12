#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PrecisionCuttableComponent.generated.h"



class UStaticMesh;
class USplineComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPrecisionCut);

// Attach to a plant that should support the precision-cut minigame (hover,
// lock camera, drag a marker along the stem, confirm to cut at that
// height). Requires a Spline Component as a sibling on this actor,
// shaped to trace the stem's actual path - first point at the base end,
// last point at the top end. This works for straight stems too (just a
// 2-point straight spline), so it's the only path definition needed;
// there's no separate socket-based mode to keep in sync.
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class UPrecisionCuttableComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPrecisionCuttableComponent();

	// Discrete mesh variants from most-cut (index 0, shortest remaining
	// stem) to least-cut (last index, nearly full height). The cut height
	// fraction (0 = base, 1 = top) picks the nearest variant on confirm.
	UPROPERTY(EditAnywhere, Category = "PrecisionCut")
	TArray<TObjectPtr<UStaticMesh>> CutVariants;

	// Optional per-plant override for the ScissorTool's cut-marker decal
	// size (X = depth, Y = width, Z = band height) - leave at (0,0,0) to
	// just use the tool's own default. Set this per-plant when a stem is
	// noticeably thicker/thinner than what the tool's default was tuned
	// for, instead of having to edit the shared tool asset every time.
	UPROPERTY(EditAnywhere, Category = "PrecisionCut")
	FVector CutMarkerDecalSizeOverride = FVector::ZeroVector;

	UPROPERTY(BlueprintAssignable, Category = "PrecisionCut")
	FOnPrecisionCut OnPrecisionCut;

	// Finds the sibling Spline Component on this actor that defines the
	// stem's path. Returns nullptr (and logs a warning) if none exists -
	// every plant using this component needs one, even straight ones.
	UFUNCTION(BlueprintPure, Category = "PrecisionCut")
	USplineComponent* GetPathSpline() const;

	// Where the marker/decal sits at fraction X along the stem - arc-
	// length parameterized, so 0.5 always means "halfway along the actual
	// path," curved or straight, not "halfway through the spline's point
	// index."
	UFUNCTION(BlueprintCallable, Category = "PrecisionCut")
	FVector GetLocationAtHeightFraction(float HeightFraction) const;

	// The stem's local direction at that point along the path - the
	// spline's tangent. Used to keep the cut-marker decal's projection
	// and roll aligned with the actual surface instead of just facing
	// the camera, which is what was causing it to stretch on curves.
	UFUNCTION(BlueprintCallable, Category = "PrecisionCut")
	FVector GetTangentAtHeightFraction(float HeightFraction) const;

	// False once the plant's been trimmed all the way down to the
	// shortest CutVariants entry - nothing shorter left to cut to.
	UFUNCTION(BlueprintPure, Category = "PrecisionCut")
	bool CanBeCutFurther() const;

	// HeightFraction: 0 = cut at the base, 1 = cut at the very top (barely
	// trimmed). Picks the nearest CutVariants entry and applies it -
	// re-callable multiple times, but a stem can't be regrown, so each
	// subsequent cut is clamped to be strictly shorter than whatever's
	// currently applied.
	UFUNCTION(BlueprintCallable, Category = "PrecisionCut")
	void ConfirmCutAtHeight(float HeightFraction);

private:
	// INDEX_NONE (-1) = original uncut mesh still showing. 0 = already at
	// the shortest available variant.
	int32 CurrentVariantIndex = INDEX_NONE;
};