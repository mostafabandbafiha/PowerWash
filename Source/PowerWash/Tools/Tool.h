#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Tool.generated.h"


class AMyCharacter;
class UAnimMontage;
class UStaticMeshComponent;

// Base class for every equippable tool. MyCharacter doesn't know or care
// whether it's holding a pressure washer, a grab tool, or a grass cutter -
// it just calls these four functions and lets the specific tool decide what
// "use" means. This is the same pattern as a Unity IWeapon/ITool interface,
// just as an Actor base class instead of a bare interface, because tools
// need their own mesh/components/state, not just a contract.
UCLASS(Abstract, Blueprintable)
class ATool : public AActor
{
	GENERATED_BODY()

public:
	ATool();

	// Everything about the tool's visuals attaches under this, so the whole
	// actor can be attached to the character's hand socket as one unit.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tool")
	TObjectPtr<USceneComponent> ToolRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tool")
	TObjectPtr<UStaticMeshComponent> ToolMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Tool")
	FText ToolDisplayName;

	// The Animation Blueprint (implementing ALI_ToolPose) that should be
	// linked onto the character's arms while this tool is equipped. Assign
	// your per-tool pose Anim Blueprint here (e.g. ABP_PressureWasherPose).
	// Left None = no pose swap, arms just use whatever's already linked.
	UPROPERTY(EditDefaultsOnly, Category = "Tool|Animation")
	TSubclassOf<UAnimInstance> ToolAnimLayerClass;

	// Plays once when this tool is equipped (e.g. a "raise tool into
	// position" motion). Optional - leave None to skip.
	UPROPERTY(EditDefaultsOnly, Category = "Tool|Animation")
	TObjectPtr<UAnimMontage> EquipMontage;

	// Plays on use - when exactly is up to each tool (PressureWasherTool
	// plays it on press, for example). Optional - leave None to skip.
	UPROPERTY(EditDefaultsOnly, Category = "Tool|Animation")
	TObjectPtr<UAnimMontage> UseMontage;

	// Name of a Socket on ToolMesh where the LEFT hand should grip (e.g. a
	// handle). Leave None for one-handed tools - the Animation Blueprint
	// checks this and skips left-hand IK entirely when unset.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tool|Animation")
	FName LeftHandGripSocketName = NAME_None;

	// Where this tool sits relative to the camera, read by the two-bone
	// IK effector calc in the FP AnimBP. X = forward distance along the
	// camera's own forward vector (this is what a plain "CameraLocation +
	// CameraForward * HoldDistance" effector already gives you - dead
	// center on the crosshair, like a floating laser pointer). Y = camera
	// right (positive pushes the tool toward the right of screen). Z =
	// camera up (negative pulls it down toward chest/hip height). Tune
	// per tool - a bulky two-handed tool and a small one-handed tool
	// shouldn't sit in the same spot.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tool|Animation")
	FVector HoldOffset = FVector(40.f, 15.f, -10.f);

	// Extra LOCAL rotation applied on top of the hand's existing pose,
	// once HoldOffset has positioned it - lets a tool sit angled (e.g.
	// tilted slightly inward/down toward a natural grip) instead of
	// whatever the underlying hold-pose animation or IK solve happens to
	// produce on its own. Same technique already used for AimPitch: fed
	// into a Transform (Modify) Bone node with "Add to Existing" rotation
	// - just a second rotation source combined into that same node. This
	// only affects rotation; HoldOffset above only affects position -
	// they're independent because the IK node controls hand position via
	// the Effector, but by default leaves hand ROTATION driven entirely
	// by the underlying pose/animation, untouched by the IK solve.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tool|Animation")
	FRotator HoldRotationOffset = FRotator::ZeroRotator;

	// Plays Montage on the character's arms AnimInstance. Public so
	// MyCharacter can trigger EquipMontage at equip time; subclasses call
	// this themselves for UseMontage at whatever moment makes sense for them.
	UFUNCTION(BlueprintCallable, Category = "Tool|Animation")
	void PlayToolMontage(UAnimMontage* Montage);

	// Called once, right after this tool is spawned and attached to the character.
	virtual void OnEquip(AMyCharacter* NewOwningCharacter);

	// Called once, right before this tool is destroyed when swapping away from it.
	virtual void OnUnequip();

	// Fires once on the exact frame the use button is pressed.
	virtual void OnUsePressed();

	// Fires every tick while the use button is held down. This is where
	// continuous effects (spraying, cutting) do their per-frame work.
	virtual void OnUseHeld(float DeltaTime);

	// Fires once on the exact frame the use button is released.
	virtual void OnUseReleased();

	// Called instead of normal camera look whenever the owning character's
	// input is locked (see AMyCharacter::SetInputLocked) - lets a tool
	// repurpose mouse movement for something else, like dragging a marker
	// during a focused interaction.
	virtual void OnLookInputWhileLocked(const FVector2D& LookDelta);

	// Fires when the player asks to rotate whatever the tool is currently
	// previewing/holding (e.g. a placement ghost) - R key and mouse wheel
	// both route here. StepDirection is the sign of the input (+1 or -1);
	// magnitude is intentionally ignored so one R press == one wheel notch.
	// bSnapModifierHeld is true while Shift is held, meaning "snap to the
	// next 15-degree increment" instead of stepping by 1 degree. Base does
	// nothing - only tools with something rotatable (DecorationTool) care.
	virtual void OnRotateInput(float StepDirection, bool bSnapModifierHeld);

protected:
	// Set by OnEquip - gives subclasses access to the character's camera,
	// world, etc. without MyCharacter needing to pass everything explicitly
	// every call.
	UPROPERTY(BlueprintReadOnly, Category = "Tool")
	TObjectPtr<AMyCharacter> OwningCharacter;
};