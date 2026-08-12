#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Interactable.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UInteractable : public UInterface
{
	GENERATED_BODY()
};

// Any Actor (door, weapon pickup, lever, whatever) implements this to be
// interactable. Same idea as a Unity IInteractable interface on a
// MonoBehaviour - the engine doesn't force interactivity through a
// specific component, you define the contract yourself.
class IInteractable
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "Interaction")
	void Interact(AActor* Interactor);
};