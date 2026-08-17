#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "MenuCameraPawn.generated.h"

class UCameraComponent;

// The pawn possessed while the main menu is up - camera only, nothing else.
// No mesh, no collision, no movement component, so there's nothing for the
// player to see or bump into behind the menu, and nothing that needs hiding.
// Spawned by AMyGameMode at whichever AMenuCameraSpawnPoint it finds in the
// level (see AMyGameMode::GetDefaultPawnClassForController_Implementation
// and ::ChoosePlayerStart_Implementation).
UCLASS()
class AMenuCameraPawn : public APawn
{
	GENERATED_BODY()

public:
	AMenuCameraPawn();

private:
	UPROPERTY(VisibleAnywhere, Category = "Menu")
	TObjectPtr<UCameraComponent> Camera;
};