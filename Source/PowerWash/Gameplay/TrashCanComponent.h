#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TrashCanComponent.generated.h"

// Attach to any Actor that should act as a trash receptacle. The Grab Tool
// checks for this component on drop - if found, the held item gets placed
// neatly instead of just falling with physics wherever you were standing.
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class UTrashCanComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// How close a dropped item's location needs to be to this actor to
	// count as "into the trash can" rather than just a normal drop.
	UPROPERTY(EditAnywhere, Category = "TrashCan")
	float DepositRadius = 60.f;

	UPROPERTY(BlueprintReadOnly, Category = "TrashCan")
	int32 ItemsDeposited = 0;

	// Called by the Grab Tool once an item is successfully placed here.
	UFUNCTION(BlueprintCallable, Category = "TrashCan")
	void NotifyItemDeposited();
};
