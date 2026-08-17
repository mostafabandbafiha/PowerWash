#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MenuCameraSpawnPoint.generated.h"

class UArrowComponent;

// Place ONE of these in each level, positioned/rotated wherever you want the
// menu camera to look while WBP_MainMenu is up. Just a transform marker -
// AMyGameMode finds it in menu mode and spawns AMenuCameraPawn at its
// location/rotation instead of using a normal PlayerStart. If a level
// doesn't have one yet, GameMode falls back to the level's regular
// PlayerStart so you still see something instead of an error.
UCLASS()
class AMenuCameraSpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	AMenuCameraSpawnPoint();

private:
	// Editor-only, just so this is visible/orientable in the viewport -
	// doesn't exist in a packaged build.
	UPROPERTY(VisibleAnywhere, Category = "Menu")
	TObjectPtr<UArrowComponent> PreviewArrow;
};