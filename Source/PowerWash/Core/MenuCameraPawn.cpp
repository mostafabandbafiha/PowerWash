#include "PowerWash/Core/MenuCameraPawn.h"
#include "Camera/CameraComponent.h"

AMenuCameraPawn::AMenuCameraPawn()
{
	PrimaryActorTick.bCanEverTick = false;

	// Plain scene root - deliberately no capsule/collision, this pawn is
	// never meant to move or be hit by anything.
	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);

	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
}