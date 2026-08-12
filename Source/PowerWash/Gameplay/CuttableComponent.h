#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CuttableComponent.generated.h"

class UNiagaraSystem;
class UStaticMesh;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCut);

// Attach to any grass/plant Actor to make it cuttable by the Grass Cutter
// tool. Handles what happens visually on cut - swap to a "mowed" mesh,
// hide, or destroy - and exposes a delegate for a future scoring/counting
// system, same pattern as TrashCanComponent.
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class UCuttableComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCuttableComponent();

	// If set, the mesh swaps to this on cut (e.g. a short mowed-stub
	// version) instead of being hidden/destroyed. Most "grass" props
	// should use this - looks like it was actually cut, not removed.
	UPROPERTY(EditAnywhere, Category = "Cuttable")
	TObjectPtr<UStaticMesh> CutMesh;

	// If true (and CutMesh is None), destroys the actor on cut instead of
	// just hiding it. Useful for small weeds/clutter you don't want
	// lingering as invisible collision in the level.
	UPROPERTY(EditAnywhere, Category = "Cuttable")
	bool bDestroyOnCut = false;

	// Optional VFX played at the plant's location on cut.
	UPROPERTY(EditAnywhere, Category = "Cuttable")
	TObjectPtr<UNiagaraSystem> CutEffect;

	UPROPERTY(BlueprintAssignable, Category = "Cuttable")
	FOnCut OnCut;

	UFUNCTION(BlueprintCallable, Category = "Cuttable")
	void Cut();

	UFUNCTION(BlueprintPure, Category = "Cuttable")
	bool IsCut() const { return bHasBeenCut; }

private:
	bool bHasBeenCut = false;
};
