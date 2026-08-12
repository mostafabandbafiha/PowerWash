#include "MyGameInstance.h"
#include "Kismet/GameplayStatics.h"

void UMyGameInstance::Init()
{
	Super::Init();
	// Load save file here, init any persistent systems, etc.
}

void UMyGameInstance::StartNewGame()
{
	// Level name below is just an example - point it at your actual game level.
	UGameplayStatics::OpenLevel(this, FName("GameLevel"));
}

void UMyGameInstance::ReturnToMainMenu()
{
	UGameplayStatics::OpenLevel(this, FName("MainMenuLevel"));
}
