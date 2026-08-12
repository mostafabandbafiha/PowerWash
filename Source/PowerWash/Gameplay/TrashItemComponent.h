#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TrashItemComponent.generated.h"

// Attach to any grabbable trash prop. Handles two things: (1) freezing
// physics simulation a short while after being dropped - a level full of
// permanently-simulating physics objects is a real, measurable performance
// cost, most of it wasted once something has come to rest - and (2) a
// place to hang simple metadata (type/point value) that a future
// scoring/counting system can read, without GrabTool needing to know
// anything about scoring itself.
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class UTrashItemComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTrashItemComponent();

	// Not used by GrabTool - purely metadata for whatever scoring/counting
	// system reads it later (e.g. via TrashCanComponent::NotifyItemDeposited).
	UPROPERTY(EditAnywhere, Category = "Trash")
	FName TrashType = TEXT("Generic");

	UPROPERTY(EditAnywhere, Category = "Trash")
	int32 PointValue = 1;

	// How long after being dropped before physics simulation is disabled.
	UPROPERTY(EditAnywhere, Category = "Trash")
	float SettleDelay = 2.f;

	// Call when the Grab Tool picks this up - re-enables physics if it had
	// been frozen, and cancels any pending freeze from a previous drop.
	UFUNCTION(BlueprintCallable, Category = "Trash")
	void NotifyGrabbed();

	// Call when the Grab Tool releases this into the open world (NOT when
	// deposited into a trash can - that case hides the item instead).
	UFUNCTION(BlueprintCallable, Category = "Trash")
	void NotifyDropped();

private:
	FTimerHandle SettleTimerHandle;

	void FreezePhysics();
};