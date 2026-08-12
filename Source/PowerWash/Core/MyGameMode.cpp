#include "MyGameMode.h"
#include "PowerWash/Player/MyCharacter.h"
#include "GameFramework/PlayerController.h"

AMyGameMode::AMyGameMode()
{
	// This is the "injection" you asked about - these are just class
	// defaults. When a player joins, GameMode spawns a PlayerController
	// and a Pawn of this class, then possesses it. Nothing more mysterious
	// than that.
	DefaultPawnClass = AMyCharacter::StaticClass();
	PlayerControllerClass = APlayerController::StaticClass(); // use engine default unless you need custom input-only logic
	// HUDClass left as default - we're doing UI via UMG + a subsystem, not AHUD.
}

void AMyGameMode::BeginPlay()
{
	Super::BeginPlay();

	// Example "level setup" hook - equivalent to your Unity game manager
	// deciding spawn point, initial state, etc. Player is already spawned
	// and possessed by the time this runs.
}
