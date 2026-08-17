#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "MyGameInstance.generated.h"


class ULevelRegistryDataAsset;
struct FLevelRegistryEntry;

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

	// --- Menu / level flow ---

	// True while the level that's currently loading/loaded should present
	// itself as the main menu (camera parked at a AMenuCameraSpawnPoint, no
	// gameplay pawn, WBP_MainMenu shown) instead of starting gameplay.
	// AMyGameMode reads this in BeginPlay to decide what to spawn and
	// whether to show the menu widget. Starts true so launching the game
	// straight into a level still opens on the menu.
	UFUNCTION(BlueprintPure, Category = "Flow")
	bool IsStartingInMenuMode() const { return bStartInMenuMode; }

	// Assign in the GameInstance's Class Defaults: the list Select Level
	// reads from. Levels[0] is what New Game loads.
	UPROPERTY(EditDefaultsOnly, Category = "Flow")
	TObjectPtr<ULevelRegistryDataAsset> LevelRegistry;

	// Read-only accessor for a Select Level widget to build its list from.
	UFUNCTION(BlueprintPure, Category = "Flow")
	TArray<FLevelRegistryEntry> GetLevelEntries() const;

	// --- Menu button actions - call these directly from WBP_MainMenu ---

	// Loads Levels[0] from LevelRegistry in play mode. No-ops with a log
	// warning if the registry is empty - assign it before testing this.
	UFUNCTION(BlueprintCallable, Category = "Flow")
	void StartNewGame();

	// Loads the level at LevelIndex (into LevelRegistry->Levels) straight
	// into play mode. No preview step for now - if you later want Select
	// Level to show that level's menu camera before committing to Play,
	// route through TravelToLevel(Level, /*bMenuMode=*/true) instead and
	// add a confirm button.
	UFUNCTION(BlueprintCallable, Category = "Flow")
	void SelectLevel(int32 LevelIndex);

	UFUNCTION(BlueprintCallable, Category = "Flow")
	void QuitToDesktop();

	// Call from a Pause Menu's "Back to Main Menu" button. Reloads the
	// current level in menu mode - since every level already doubles as
	// its own menu backdrop, this doesn't need to know which level it's
	// on, it just re-enters the one that's already loaded.
	UFUNCTION(BlueprintCallable, Category = "Flow")
	void ReturnToMainMenu();

	// --- Reserved for later - Continue / Settings / Save ---
	// Deliberately not implemented yet. When a save system exists, this is
	// where "last played level + player transform" and a save-slot
	// reference belong, so a Continue button has something to read.
	// UPROPERTY(BlueprintReadOnly, Category = "Flow")
	// TSoftObjectPtr<UWorld> LastPlayedLevel;

private:
	UPROPERTY(BlueprintReadOnly, Category = "Flow", meta = (AllowPrivateAccess = "true"))
	bool bStartInMenuMode = true;

	// Shared by StartNewGame/SelectLevel - sets the mode flag then travels.
	void TravelToLevel(const TSoftObjectPtr<UWorld>& Level, bool bMenuMode);
};