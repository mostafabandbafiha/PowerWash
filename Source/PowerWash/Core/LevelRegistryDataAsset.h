#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelRegistryDataAsset.generated.h"

// One entry in the level list. Add a Thumbnail texture once you have level
// art to show in the Select Level panel - safe to leave unset for now.
USTRUCT(BlueprintType)
struct FLevelRegistryEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
	TSoftObjectPtr<UWorld> Level;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
	TSoftObjectPtr<UTexture2D> Thumbnail;
};

// Create ONE of these as a Data Asset in the editor (Content Browser ->
// Add -> Miscellaneous -> Data Asset -> LevelRegistryDataAsset), fill in
// Levels in the order you want them to appear in Select Level, then assign
// it to MyGameInstance's LevelRegistry property in Project Settings ->
// Maps & Modes, or on your GameInstance Blueprint's Class Defaults.
// New Game always loads Levels[0].
UCLASS()
class ULevelRegistryDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
	TArray<FLevelRegistryEntry> Levels;
};