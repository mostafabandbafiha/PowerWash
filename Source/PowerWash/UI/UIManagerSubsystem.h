#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UIManagerSubsystem.generated.h"

class UUserWidget;

// This is the actual equivalent of your Unity "UI manager that holds all
// windows and enables/disables them" - NOT the AHUD class. A
// GameInstanceSubsystem is auto-created alongside GameInstance, survives
// level loads, and is a clean place to own your widget instances/stack.
//
// Usage from anywhere: GetGameInstance()->GetSubsystem<UUIManagerSubsystem>()
UCLASS()
class UUIManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// Show a widget of the given class - creates it once and reuses it,
	// like enabling a pre-instantiated window in Unity.
	UFUNCTION(BlueprintCallable, Category = "UI")
	UUserWidget* ShowWidget(TSubclassOf<UUserWidget> WidgetClass);

	UFUNCTION(BlueprintCallable, Category = "UI")
	void HideWidget(TSubclassOf<UUserWidget> WidgetClass);

	UFUNCTION(BlueprintCallable, Category = "UI")
	void HideAll();

private:
	// Cache so we don't recreate the same widget every time it's shown.
	UPROPERTY()
	TMap<TSubclassOf<UUserWidget>, TObjectPtr<UUserWidget>> WidgetCache;
};
