#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "MyGameInstance.generated.h"

// This is created ONCE when the game process starts and survives every
// level load (main menu -> game level -> game over -> menu again, etc).
// Equivalent to your Unity "boot scene" singleton that you DontDestroyOnLoad.
// Put anything here that must persist across levels: save data, global
// settings, "which level to load next", references you don't want to
// re-find every level.
UCLASS()
class UMyGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;

	// Example: simple persistent save-game style data.
	UPROPERTY(BlueprintReadWrite, Category = "SaveData")
	int32 PlayerHighScore = 0;

	// Example helper you'd call from a menu widget button.
	UFUNCTION(BlueprintCallable, Category = "Flow")
	void StartNewGame();

	UFUNCTION(BlueprintCallable, Category = "Flow")
	void ReturnToMainMenu();
};
