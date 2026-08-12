#include "PowerWash/Player/MyCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PowerWash/Interaction/Interactable.h"
#include "PowerWash/Tools/Tool.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "PowerWash/Tools/DecorationTool.h"



AMyCharacter::AMyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.f, 0.f, 64.f));
	FirstPersonCamera->bUsePawnControlRotation = true;

	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.2f;
}

void AMyCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
			ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}

	if (StartingToolClass)
	{
		EquipTool(StartingToolClass);
	}
}

void AMyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsUsingTool && EquippedTool)
	{
		EquippedTool->OnUseHeld(DeltaTime);
	}

	if (bIsIncreasingSunTime)
	{
		OnSunTimeStepRequested.Broadcast(SunTimeChangeRatePerSecond * DeltaTime);
	}
	if (bIsDecreasingSunTime)
	{
		OnSunTimeStepRequested.Broadcast(-SunTimeChangeRatePerSecond * DeltaTime);
	}
}

void AMyCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)     EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMyCharacter::Move);
		if (LookAction)     EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMyCharacter::Look);
		if (InteractAction) EIC->BindAction(InteractAction, ETriggerEvent::Started, this, &AMyCharacter::DoInteract);

		if (UseToolAction)
		{
			EIC->BindAction(UseToolAction, ETriggerEvent::Started, this, &AMyCharacter::StartUsingTool);
			EIC->BindAction(UseToolAction, ETriggerEvent::Completed, this, &AMyCharacter::StopUsingTool);
		}

		if (EquipSlot1Action) EIC->BindAction(EquipSlot1Action, ETriggerEvent::Started, this, &AMyCharacter::EquipSlot1);
		if (EquipSlot2Action) EIC->BindAction(EquipSlot2Action, ETriggerEvent::Started, this, &AMyCharacter::EquipSlot2);
		if (EquipSlot3Action) EIC->BindAction(EquipSlot3Action, ETriggerEvent::Started, this, &AMyCharacter::EquipSlot3);
		if (EquipSlot4Action) EIC->BindAction(EquipSlot4Action, ETriggerEvent::Started, this, &AMyCharacter::EquipSlot4);
		if (EquipSlot5Action) EIC->BindAction(EquipSlot5Action, ETriggerEvent::Started, this, &AMyCharacter::EquipSlot5);

		if (RotateStepAction)  EIC->BindAction(RotateStepAction, ETriggerEvent::Started, this, &AMyCharacter::RotateStep);
		if (RotateWheelAction) EIC->BindAction(RotateWheelAction, ETriggerEvent::Triggered, this, &AMyCharacter::RotateWheel);

		if (ToolWheelAction)
		{
			EIC->BindAction(ToolWheelAction, ETriggerEvent::Started, this, &AMyCharacter::OnToolWheelActionStarted);
			EIC->BindAction(ToolWheelAction, ETriggerEvent::Completed, this, &AMyCharacter::OnToolWheelActionCompleted);
		}

		if (CycleDecorationNextAction) EIC->BindAction(CycleDecorationNextAction, ETriggerEvent::Started, this, &AMyCharacter::CycleDecorationNext);
		if (CycleDecorationPrevAction) EIC->BindAction(CycleDecorationPrevAction, ETriggerEvent::Started, this, &AMyCharacter::CycleDecorationPrevious);
		if (ToggleDayNightUIAction) EIC->BindAction(ToggleDayNightUIAction, ETriggerEvent::Started, this, &AMyCharacter::ToggleDayNightUI);
		if (IncreaseSunTimeAction)
		{
			EIC->BindAction(IncreaseSunTimeAction, ETriggerEvent::Started, this, &AMyCharacter::StartIncreasingSunTime);
			EIC->BindAction(IncreaseSunTimeAction, ETriggerEvent::Completed, this, &AMyCharacter::StopIncreasingSunTime);
		}
		if (DecreaseSunTimeAction)
		{
			EIC->BindAction(DecreaseSunTimeAction, ETriggerEvent::Started, this, &AMyCharacter::StartDecreasingSunTime);
			EIC->BindAction(DecreaseSunTimeAction, ETriggerEvent::Completed, this, &AMyCharacter::StopDecreasingSunTime);
		}
	}
}

void AMyCharacter::Move(const FInputActionValue& Value)
{
	if (bInputLocked || bIsRadialMenuOpen) return; // no walking during a focused interaction or with the wheel open

	const FVector2D MoveVector = Value.Get<FVector2D>();
	if (!Controller) return;

	const FRotator YawRotation(0, Controller->GetControlRotation().Yaw, 0);
	const FVector Forward = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector Right = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(Forward, MoveVector.Y);
	AddMovementInput(Right, MoveVector.X);
}

void AMyCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookVector = Value.Get<FVector2D>();

	if (bIsRadialMenuOpen)
	{
		// Accumulate like a virtual joystick: mouse only ever gives
		// deltas (no absolute cursor position while captured), so we
		// build up a direction+magnitude from repeated small deltas and
		// clamp it to a unit circle. Y inverted so "mouse up" reads as
		// "up" in the wheel, matching visual expectation rather than the
		// camera's own up/down look convention.
		WheelAimVector += FVector2D(LookVector.X, -LookVector.Y);
		WheelAimVector = WheelAimVector.GetClampedToMaxSize(1.f);
		return;
	}

	if (bInputLocked)
	{
		// Repurpose mouse movement for whatever the equipped tool wants
		// instead of rotating the camera.
		if (EquippedTool)
		{
			EquippedTool->OnLookInputWhileLocked(LookVector);
		}
		return;
	}

	AddControllerYawInput(LookVector.X);
	AddControllerPitchInput(LookVector.Y);
}

void AMyCharacter::DoInteract(const FInputActionValue& Value)
{
	FVector Start = FirstPersonCamera->GetComponentLocation();
	FVector End = Start + FirstPersonCamera->GetForwardVector() * 300.f;

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		if (Hit.GetActor() && Hit.GetActor()->Implements<UInteractable>())
		{
			IInteractable::Execute_Interact(Hit.GetActor(), this);
		}
	}
}

void AMyCharacter::StartUsingTool(const FInputActionValue& Value)
{
	bIsUsingTool = true;
	if (EquippedTool) EquippedTool->OnUsePressed();
}

void AMyCharacter::StopUsingTool(const FInputActionValue& Value)
{
	bIsUsingTool = false;
	if (EquippedTool) EquippedTool->OnUseReleased();
}

void AMyCharacter::EquipSlot1(const FInputActionValue& Value) { EquipTool(PressureWasherClass); }
void AMyCharacter::EquipSlot2(const FInputActionValue& Value) { EquipTool(GrabToolClass); }
void AMyCharacter::EquipSlot3(const FInputActionValue& Value) { EquipTool(GrassCutterClass); }
void AMyCharacter::EquipSlot4(const FInputActionValue& Value) { EquipTool(DecorationToolClass); }
void AMyCharacter::EquipSlot5(const FInputActionValue& Value) { EquipTool(ScissorToolClass); }

void AMyCharacter::EquipToolBySlot(int32 Slot)
{
	// Same mapping the number keys use, just callable from UI too (the
	// wheel's confirm step, a toolbar button, etc.) without duplicating
	// the slot->class table anywhere else.
	switch (Slot)
	{
	case 1: EquipTool(PressureWasherClass); break;
	case 2: EquipTool(GrabToolClass); break;
	case 3: EquipTool(GrassCutterClass); break;
	case 4: EquipTool(DecorationToolClass); break;
	case 5: EquipTool(ScissorToolClass); break;
	default: break; // out-of-range slot - silently ignored, same spirit as EquipTool's null-class no-op
	}
}

void AMyCharacter::RotateStep(const FInputActionValue& Value)
{
	// R key always steps in the positive direction - reverse comes from
	// the mouse wheel's negative scroll instead (see class comment).
	if (EquippedTool) EquippedTool->OnRotateInput(1.f, IsSnapModifierHeld());
}

void AMyCharacter::RotateWheel(const FInputActionValue& Value)
{
	const float WheelValue = Value.Get<float>();
	if (FMath::IsNearlyZero(WheelValue)) return;

	// Magnitude deliberately ignored - one notch is always exactly one
	// step, same as one R press, regardless of how "hard" the wheel moved.
	const float StepDirection = FMath::Sign(WheelValue);
	if (EquippedTool) EquippedTool->OnRotateInput(StepDirection, IsSnapModifierHeld());
}

bool AMyCharacter::IsSnapModifierHeld() const
{
	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		return PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
	}
	return false;
}

void AMyCharacter::EquipTool(TSubclassOf<ATool> ToolClass)
{
	if (!ToolClass) return;

	// Switching tools while mid-use (button still held) would otherwise
	// leave the old tool's effect stuck on - force-release it first.
	if (bIsUsingTool && EquippedTool)
	{
		EquippedTool->OnUseReleased();
	}

	if (EquippedTool)
	{
		if (EquippedTool->ToolAnimLayerClass)
		{
			GetMesh()->UnlinkAnimClassLayers(EquippedTool->ToolAnimLayerClass);
		}

		EquippedTool->OnUnequip();
		EquippedTool->Destroy();
		EquippedTool = nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	EquippedTool = GetWorld()->SpawnActor<ATool>(ToolClass, SpawnParams);

	if (EquippedTool)
	{
		EquippedTool->AttachToComponent(
			GetMesh(),
			FAttachmentTransformRules::SnapToTargetNotIncludingScale,
			HandSocketName
		);
		EquippedTool->OnEquip(this);

		if (EquippedTool->ToolAnimLayerClass)
		{
			GetMesh()->LinkAnimClassLayers(EquippedTool->ToolAnimLayerClass);
		}

		EquippedTool->PlayToolMontage(EquippedTool->EquipMontage);
	}

	// Broadcast even if EquippedTool ended up null (e.g. SpawnActor
	// somehow failed) - UI should defensively handle a null tool by
	// clearing its highlight rather than assuming this always fires with
	// something valid.
	OnToolEquipped.Broadcast(EquippedTool);
}

void AMyCharacter::OpenToolWheel()
{
	// Refuses to open while a tool has focus-locked input (e.g. Scissor's
	// focus mode) - the two are mutually exclusive, per SetInputLocked's
	// matching guard.
	if (bIsRadialMenuOpen || bInputLocked) return;

	UE_LOG(LogTemp, Warning, TEXT("[ToolWheel] OpenToolWheel called"));

	bIsRadialMenuOpen = true;
	WheelAimVector = FVector2D::ZeroVector;

	// Using time dilation rather than SetGamePaused - a true engine pause
	// stops this Pawn's own Tick, and there's a known category of Enhanced
	// Input issue where a held key's trigger state can get confused if
	// the pause state flips mid-hold. That's the working theory for the
	// blinking, but it's unconfirmed - the UE_LOG calls here and in
	// CloseToolWheel/the two input callbacks below are temporary, just to
	// see exactly how many times each actually fires per hold before
	// concluding anything further.
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), KINDA_SMALL_NUMBER);
	OnToolWheelOpened.Broadcast();
}

void AMyCharacter::CloseToolWheel()
{
	if (!bIsRadialMenuOpen) return;

	UE_LOG(LogTemp, Warning, TEXT("[ToolWheel] CloseToolWheel called"));

	// Broadcast BEFORE resetting state below - a widget bound to this can
	// still call GetWheelAimVector() during its own handler to work out
	// what was hovered and call EquipToolBySlot() itself, before the aim
	// vector and open flag get reset out from under it.
	OnToolWheelClosed.Broadcast();

	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.f);
	bIsRadialMenuOpen = false;
	WheelAimVector = FVector2D::ZeroVector;
}

void AMyCharacter::OnToolWheelActionStarted(const FInputActionValue& Value)
{
	UE_LOG(LogTemp, Warning, TEXT("[ToolWheel] Started event received"));
	OpenToolWheel();
}

void AMyCharacter::OnToolWheelActionCompleted(const FInputActionValue& Value)
{
	UE_LOG(LogTemp, Warning, TEXT("[ToolWheel] Completed event received"));
	CloseToolWheel();
}

void AMyCharacter::CycleDecorationNext(const FInputActionValue& Value)
{
	if (ADecorationTool* DecorationTool = Cast<ADecorationTool>(EquippedTool))
	{
		DecorationTool->CycleNext();
	}
	// Silently does nothing for any other equipped tool - same no-op
	// spirit as EquipTool's null-class handling elsewhere.
}

void AMyCharacter::CycleDecorationPrevious(const FInputActionValue& Value)
{
	if (ADecorationTool* DecorationTool = Cast<ADecorationTool>(EquippedTool))
	{
		DecorationTool->CyclePrevious();
	}
}

void AMyCharacter::ToggleDayNightUI(const FInputActionValue& Value)
{
	OnDayNightUIToggleRequested.Broadcast();
}

void AMyCharacter::StartIncreasingSunTime(const FInputActionValue& Value)
{
	bIsIncreasingSunTime = true;
}

void AMyCharacter::StopIncreasingSunTime(const FInputActionValue& Value)
{
	bIsIncreasingSunTime = false;
}

void AMyCharacter::StartDecreasingSunTime(const FInputActionValue& Value)
{
	bIsDecreasingSunTime = true;
}

void AMyCharacter::StopDecreasingSunTime(const FInputActionValue& Value)
{
	bIsDecreasingSunTime = false;
}