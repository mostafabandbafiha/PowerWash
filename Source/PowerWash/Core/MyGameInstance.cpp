#include "PowerWash/Core/MyGameInstance.h"
#include "PowerWash/Core/LevelRegistryDataAsset.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"


void UMyGameInstance::Init()
{
	Super::Init();
	// Load save file here, init any persistent systems, etc.
}

TArray<FLevelRegistryEntry> UMyGameInstance::GetLevelEntries() const
{
	return LevelRegistry ? LevelRegistry->Levels : TArray<FLevelRegistryEntry>();
}

void UMyGameInstance::StartNewGame()
{
	if (!LevelRegistry || LevelRegistry->Levels.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("UMyGameInstance::StartNewGame - LevelRegistry is empty. Assign a ULevelRegistryDataAsset with at least one level in the GameInstance's Class Defaults."));
		return;
	}

	TravelToLevel(LevelRegistry->Levels[0].Level, /*bMenuMode=*/false);
}

void UMyGameInstance::SelectLevel(int32 LevelIndex)
{
	if (!LevelRegistry || !LevelRegistry->Levels.IsValidIndex(LevelIndex))
	{
		UE_LOG(LogTemp, Warning, TEXT("UMyGameInstance::SelectLevel - index %d is out of range."), LevelIndex);
		return;
	}

	TravelToLevel(LevelRegistry->Levels[LevelIndex].Level, /*bMenuMode=*/false);
}

void UMyGameInstance::QuitToDesktop()
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
	}
}

void UMyGameInstance::ReturnToMainMenu()
{
	bStartInMenuMode = true;
	if (UWorld* World = GetWorld())
	{
		UGameplayStatics::OpenLevel(this, FName(*World->GetName()));
	}
}

void UMyGameInstance::TravelToLevel(const TSoftObjectPtr<UWorld>& Level, bool bMenuMode)
{
	if (Level.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("UMyGameInstance::TravelToLevel - level reference is unset in the LevelRegistry entry."));
		return;
	}

	// Set BEFORE OpenLevel - the new level's AMyGameMode::BeginPlay reads
	// this flag on the very first tick of the new level to decide what to
	// spawn, so it has to already be correct by the time travel happens.
	bStartInMenuMode = bMenuMode;
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, Level);
}