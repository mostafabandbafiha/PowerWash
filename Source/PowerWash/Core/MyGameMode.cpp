#include "PowerWash/Core/MyGameMode.h"
#include "PowerWash/Player/MyCharacter.h"
#include "PowerWash/Core/MenuCameraPawn.h"
#include "PowerWash/Core/MenuCameraSpawnPoint.h"
#include "PowerWash/Core/MyGameInstance.h"
#include "PowerWash/UI/UIManagerSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/UserWidget.h"


AMyGameMode::AMyGameMode()
{
	// This is the "injection" you asked about - these are just class
	// defaults. When a player joins, GameMode spawns a PlayerController
	// and a Pawn of whichever class GetDefaultPawnClassForController_
	// Implementation returns below, then possesses it.
	DefaultPawnClass = AMyCharacter::StaticClass();
	PlayerControllerClass = APlayerController::StaticClass(); // use engine default unless you need custom input-only logic
	MenuCameraPawnClass = AMenuCameraPawn::StaticClass();
	// HUDClass left as default - we're doing UI via UMG + a subsystem, not AHUD.
}

void AMyGameMode::BeginPlay()
{
	Super::BeginPlay();

	// Player is already spawned and possessed by the time this runs (as
	// either AMyCharacter or AMenuCameraPawn, decided above). All that's
	// left here is showing/hiding the menu widget to match.
	const UMyGameInstance* GI = GetGameInstance<UMyGameInstance>();
	const bool bMenuMode = GI && GI->IsStartingInMenuMode();

	if (UGameInstance* MutableGI = GetGameInstance())
	{
		if (UUIManagerSubsystem* UI = MutableGI->GetSubsystem<UUIManagerSubsystem>())
		{
			if (MainMenuWidgetClass)
			{
				if (bMenuMode)
				{
					UI->ShowWidget(MainMenuWidgetClass);
				}
				else
				{
					UI->HideWidget(MainMenuWidgetClass);
				}
			}
		}
	}
}

UClass* AMyGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	const UMyGameInstance* GI = GetGameInstance<UMyGameInstance>();
	if (GI && GI->IsStartingInMenuMode() && MenuCameraPawnClass)
	{
		return MenuCameraPawnClass;
	}
	return Super::GetDefaultPawnClassForController_Implementation(InController);
}

AActor* AMyGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	const UMyGameInstance* GI = GetGameInstance<UMyGameInstance>();
	if (GI && GI->IsStartingInMenuMode())
	{
		TArray<AActor*> SpawnPoints;
		UGameplayStatics::GetAllActorsOfClass(this, AMenuCameraSpawnPoint::StaticClass(), SpawnPoints);
		if (SpawnPoints.Num() > 0)
		{
			return SpawnPoints[0];
		}
		// No AMenuCameraSpawnPoint placed in this level yet - fall through
		// to the normal PlayerStart so you still see something instead of
		// a "no PlayerStart found" error.
	}
	return Super::ChoosePlayerStart_Implementation(Player);
}