#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MyCharacter.generated.h"


class ATool;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

// Broadcast once, right after EquippedTool changes - lets UI (a toolbar,
// a wheel's confirm feedback, etc.) react without polling every frame.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnToolEquipped, ATool*, NewTool);

// Broadcast when the tool wheel opens/closes - UI shows/hides itself off
// these rather than polling IsRadialMenuOpen every Tick just to catch the
// transition. Continuous aim direction while open is still polled (via
// GetWheelAimVector) since that genuinely changes every frame.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnToolWheelOpened);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnToolWheelClosed);

// Broadcast each time H is pressed - the day/night panel widget tracks
// its own open/closed state and flips it on each broadcast, same "C++
// fires the event, UI owns its own visibility" split used for the
// decoration panel.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDayNightUIToggleRequested);

// Broadcast every Tick while E or Q is held - StepDirection is already
// scaled by SunTimeChangeRatePerSecond and DeltaTime, i.e. it's a ready-
// to-add hours delta for that frame, not a fixed +1/-1 per press. This
// keeps the scrub speed framerate-independent - same "tune per-second,
// not per-frame" approach used elsewhere in this project. The day/night
// panel widget is still responsible for ignoring this while it's not
// open (same reasoning as FOnDayNightUIToggleRequested above).
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSunTimeStepRequested, float, StepDirection);

// Character = Pawn + CharacterMovementComponent (walk/jump/crouch built in
// for free). This class covers: camera, movement/look input, interaction,
// and tool equip/use forwarding. It deliberately knows NOTHING about what
// a "pressure washer" or "grass cutter" actually does - that logic lives
// entirely in ATool subclasses. This class just forwards input to whatever
// tool is currently equipped.
UCLASS()
class AMyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMyCharacter();

	UFUNCTION(BlueprintCallable, Category = "Camera")
	UCameraComponent* GetFirstPersonCamera() const { return FirstPersonCamera; }

	// Camera pitch, normalized to a sane -180..180 range - feed this into a
	// Transform (Modify) Bone node in your Animation Blueprints to make the
	// held tool tilt up/down as the player looks up/down.
	UFUNCTION(BlueprintPure, Category = "Camera")
	float GetAimPitch() const { return FRotator::NormalizeAxis(GetControlRotation().Pitch); }

	// True while the use button is held - read this from a tool's linked
	// Animation Blueprint to drive a Hold <-> Active state transition
	// (e.g. spraying, cutting) inside that tool's own state machine.
	UFUNCTION(BlueprintPure, Category = "Tools")
	bool IsUsingTool() const { return bIsUsingTool; }

	// Spawns ToolClass, attaches it to the hand socket, and makes it the
	// active tool - destroying whatever was equipped before. Exposed as
	// BlueprintCallable so you can also trigger tool swaps from UI/Blueprint
	// if needed later (e.g. a radial tool-select menu).
	UFUNCTION(BlueprintCallable, Category = "Tools")
	void EquipTool(TSubclassOf<ATool> ToolClass);

	// Equips whichever of the 5 tool-class slots below matches Slot
	// (1-5) - the same mapping the number keys already use. This is what
	// both a toolbar widget and the wheel's confirm step should call,
	// rather than duplicating the slot->class mapping in Blueprint.
	// Silently does nothing for an out-of-range or empty slot.
	UFUNCTION(BlueprintCallable, Category = "Tools")
	void EquipToolBySlot(int32 Slot);

	// Fires once right after EquippedTool changes (including at the
	// start of the level, from BeginPlay's starting-tool equip).
	UPROPERTY(BlueprintAssignable, Category = "Tools")
	FOnToolEquipped OnToolEquipped;

	// Locks/unlocks Move and Look input. While locked, Move does nothing
	// and Look is redirected to the equipped tool's OnLookInputWhileLocked
	// instead of rotating the camera - used for focused interactions like
	// precision cutting where mouse movement should drive something else.
	UFUNCTION(BlueprintCallable, Category = "Input")
	void SetInputLocked(bool bLocked)
	{
		// Mutually exclusive with the tool wheel (see Tool Wheel section
		// below) - refuses to lock for a focused tool interaction (e.g.
		// Scissor's focus mode) while the wheel is open.
		if (bLocked && bIsRadialMenuOpen) return;
		bInputLocked = bLocked;
	}

	UFUNCTION(BlueprintPure, Category = "Input")
	bool IsInputLocked() const { return bInputLocked; }

	// --- Tool wheel ---
	// A separate lock from SetInputLocked above: that one is owned by
	// whichever tool is equipped (Scissor's focus mode). This one is
	// owned by the character itself, for a radial tool-select menu that
	// isn't tied to any one tool. The two refuse to overlap - opening the
	// wheel while tool-focus-locked (or vice versa) is a no-op.

	UFUNCTION(BlueprintCallable, Category = "Tool Wheel")
	void OpenToolWheel();

	// Closes the wheel. Call this from the wheel widget's own confirm
	// logic AFTER it's done reading GetWheelAimVector() to decide what
	// was selected - OnToolWheelClosed broadcasts before internal state
	// resets, so a handler bound to it can still read a valid aim vector
	// during that same call if it needs to (see the C++ implementation
	// for the exact ordering).
	UFUNCTION(BlueprintCallable, Category = "Tool Wheel")
	void CloseToolWheel();

	UFUNCTION(BlueprintPure, Category = "Tool Wheel")
	bool IsToolWheelOpen() const { return bIsRadialMenuOpen; }

	// Accumulated 2D aim direction while the wheel is open, clamped to
	// unit length - X = right, Y = up. Resets to zero every time the
	// wheel opens. Poll this from the wheel widget's Tick to find the
	// current angle (and therefore hovered segment); don't wait for an
	// event, since this changes continuously as the player moves the
	// mouse/stick.
	UFUNCTION(BlueprintPure, Category = "Tool Wheel")
	FVector2D GetWheelAimVector() const { return WheelAimVector; }

	UPROPERTY(BlueprintAssignable, Category = "Tool Wheel")
	FOnToolWheelOpened OnToolWheelOpened;

	UPROPERTY(BlueprintAssignable, Category = "Tool Wheel")
	FOnToolWheelClosed OnToolWheelClosed;

	UPROPERTY(BlueprintAssignable, Category = "UI")
	FOnDayNightUIToggleRequested OnDayNightUIToggleRequested;

	UPROPERTY(BlueprintAssignable, Category = "UI")
	FOnSunTimeStepRequested OnSunTimeStepRequested;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	// --- Camera ---
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	// --- Enhanced Input (assign these in the Blueprint subclass / editor) ---
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;

	// Fires the currently equipped tool's Use functions (spray/grab/cut -
	// tool decides what "use" means).
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> UseToolAction;

	// Number-key tool switching. Each is bound to a specific slot below.
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> EquipSlot1Action;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> EquipSlot2Action;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> EquipSlot3Action;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> EquipSlot4Action;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> EquipSlot5Action;

	// R key - single fixed direction (+1 step) per press. Mouse wheel
	// covers the reverse direction naturally (scroll down = negative).
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> RotateStepAction;

	// Mouse Wheel Axis - value sign gives rotation direction, magnitude
	// is ignored (one notch == one step, same as one R press).
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> RotateWheelAction;

	// Hold to open the tool wheel, release to confirm whatever segment
	// the wheel widget currently has hovered.
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> ToolWheelAction;

	// Cycles the decoration catalog forward/back while the Decoration
	// Tool is equipped - no-ops for any other tool.
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> CycleDecorationNextAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> CycleDecorationPrevAction;

	// Toggles the day/night panel open/closed - see
	// FOnDayNightUIToggleRequested above for how the open/closed state
	// itself is tracked (in the widget, not here).
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> ToggleDayNightUIAction;

	// Same E/Q keys as decoration cycling - fine since only one of the
	// two panels/tools that consume them should ever be active at once
	// in normal play, but worth knowing if you ever see both fire off a
	// single keypress.
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> IncreaseSunTimeAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> DecreaseSunTimeAction;

	// How fast holding E/Q scrubs time, in hours-per-second. Tune to
	// taste - higher feels more like a fast-forward, lower feels more
	// like precise scrubbing.
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	float SunTimeChangeRatePerSecond = 2.f;

	// --- Input callbacks ---
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void DoInteract(const FInputActionValue& Value);
	void StartUsingTool(const FInputActionValue& Value);
	void StopUsingTool(const FInputActionValue& Value);
	void EquipSlot1(const FInputActionValue& Value);
	void EquipSlot2(const FInputActionValue& Value);
	void EquipSlot3(const FInputActionValue& Value);
	void EquipSlot4(const FInputActionValue& Value);
	void EquipSlot5(const FInputActionValue& Value);
	void RotateStep(const FInputActionValue& Value);
	void RotateWheel(const FInputActionValue& Value);
	void OnToolWheelActionStarted(const FInputActionValue& Value);
	void OnToolWheelActionCompleted(const FInputActionValue& Value);
	void CycleDecorationNext(const FInputActionValue& Value);
	void CycleDecorationPrevious(const FInputActionValue& Value);
	void ToggleDayNightUI(const FInputActionValue& Value);
	void StartIncreasingSunTime(const FInputActionValue& Value);
	void StopIncreasingSunTime(const FInputActionValue& Value);
	void StartDecreasingSunTime(const FInputActionValue& Value);
	void StopDecreasingSunTime(const FInputActionValue& Value);

	// Shared by RotateStep/RotateWheel - true while either Shift key is down.
	bool IsSnapModifierHeld() const;

	// --- Tools ---

	// The three tool classes, assignable per-slot in BP_MyCharacter's Class
	// Defaults. Leave a slot empty until that tool actually exists - EquipTool
	// safely no-ops on a null class.
	UPROPERTY(EditDefaultsOnly, Category = "Tools")
	TSubclassOf<ATool> PressureWasherClass;

	UPROPERTY(EditDefaultsOnly, Category = "Tools")
	TSubclassOf<ATool> GrabToolClass;

	UPROPERTY(EditDefaultsOnly, Category = "Tools")
	TSubclassOf<ATool> GrassCutterClass;

	UPROPERTY(EditDefaultsOnly, Category = "Tools")
	TSubclassOf<ATool> DecorationToolClass;

	UPROPERTY(EditDefaultsOnly, Category = "Tools")
	TSubclassOf<ATool> ScissorToolClass;

	// Which tool the player starts the level holding.
	UPROPERTY(EditDefaultsOnly, Category = "Tools")
	TSubclassOf<ATool> StartingToolClass;

	// Name of the socket on GetMesh() (the arms mesh) that tools attach to.
	// Create this socket in the Skeleton editor once you have an arms mesh.
	UPROPERTY(EditDefaultsOnly, Category = "Tools")
	FName HandSocketName = TEXT("hand_r");

	UPROPERTY(BlueprintReadOnly, Category = "Tools")
	TObjectPtr<ATool> EquippedTool;

	// True while the use button is held - drives whether EquippedTool gets
	// OnUseHeld called every Tick.
	bool bIsUsingTool = false;

	// Same pattern as bIsUsingTool above - true while E/Q is held, checked
	// in Tick to broadcast a continuous scrub instead of one step per
	// press.
	bool bIsIncreasingSunTime = false;
	bool bIsDecreasingSunTime = false;

	bool bInputLocked = false;

	// --- Tool wheel state ---
	bool bIsRadialMenuOpen = false;
	FVector2D WheelAimVector = FVector2D::ZeroVector;
};