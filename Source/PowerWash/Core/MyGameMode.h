#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MyGameMode.generated.h"

class UUserWidget;

// GameMode's real job for single-player: hold the class references (Pawn,
// PlayerController, HUD) and do any "start of level" setup. It auto-spawns
// a PlayerController and possesses a Pawn at a chosen start actor - you
// don't write that spawn code yourself, you just influence which class and
// which start actor it picks (see the two overrides below).
//
// Keep this thin. If you want a Unity-style "game manager" that does more
// (spawn waves, track objectives, etc), either put that logic here in
// BeginPlay, or spawn a separate manager Actor from here - both are normal.
UCLASS()
class AMyGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMyGameMode();

	// Possessed instead of DefaultPawnClass whenever the loading level is in
	// menu mode (see UMyGameInstance::IsStartingInMenuMode). Defaults to
	// AMenuCameraPawn in the constructor - only change this on a per-level
	// GameMode Blueprint subclass if you need something different.
	UPROPERTY(EditDefaultsOnly, Category = "Menu")
	TSubclassOf<APawn> MenuCameraPawnClass;

	// Shown via UUIManagerSubsystem whenever the level is in menu mode,
	// hidden otherwise. Assign your WBP_MainMenu here (or override on a
	// GameMode Blueprint subclass if different levels need different menus).
	UPROPERTY(EditDefaultsOnly, Category = "Menu")
	TSubclassOf<UUserWidget> MainMenuWidgetClass;

protected:
	virtual void BeginPlay() override;

	// Returns MenuCameraPawnClass instead of DefaultPawnClass while the
	// level is in menu mode - this is what keeps AMyCharacter from ever
	// spawning at all in the menu, rather than spawning it and hiding it.
	virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;

	// Returns the level's AMenuCameraSpawnPoint instead of the normal
	// PlayerStart while in menu mode, so the pawn above spawns exactly
	// where you positioned that marker. Falls back to the normal
	// PlayerStart if the level doesn't have a spawn point placed yet.
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
};