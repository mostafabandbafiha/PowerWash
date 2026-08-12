#pragma once

#include "CoreMinimal.h"
#include "Tool.h"
#include "GrabTool.generated.h"

class UPhysicsHandleComponent;

UCLASS()
class AGrabTool : public ATool
{
	GENERATED_BODY()

public:
	AGrabTool();

	// Toggle: pressed once with nothing held -> grab. Pressed again while
	// holding something -> drop/deposit. Deliberately NOT held-to-carry -
	// carrying an object shouldn't require the player to keep a button
	// pinned down the whole time.
	virtual void OnUsePressed() override;

	virtual void OnUnequip() override;

	virtual void Tick(float DeltaTime) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grab")
	TObjectPtr<UPhysicsHandleComponent> PhysicsHandle;

	// Where held objects are carried to, in front of the camera. Position
	// this in the Blueprint relative to ToolMesh, or leave default and
	// adjust once you can see it in-game.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grab")
	TObjectPtr<USceneComponent> HoldPoint;

	UPROPERTY(EditDefaultsOnly, Category = "Grab")
	float GrabRange = 300.f;

	UPROPERTY(EditDefaultsOnly, Category = "Grab")
	float HoldDistance = 150.f;

private:
	void TryGrab();
	void Drop();

	bool bIsHolding = false;
};
