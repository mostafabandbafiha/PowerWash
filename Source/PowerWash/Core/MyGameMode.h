#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MyGameMode.generated.h"

// GameMode's real job for single-player: hold the class references (Pawn,
// PlayerController, HUD) and do any "start of level" setup. It auto-spawns
// a PlayerController and possesses a Pawn of DefaultPawnClass at a
// PlayerStart actor in the level - you don't write that spawn code yourself.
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

protected:
	virtual void BeginPlay() override;
};
