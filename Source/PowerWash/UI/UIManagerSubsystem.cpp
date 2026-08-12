#include "UIManagerSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"

void UUIManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

UUserWidget* UUIManagerSubsystem::ShowWidget(TSubclassOf<UUserWidget> WidgetClass)
{
	if (!WidgetClass) return nullptr;

	UUserWidget* Widget = nullptr;

	if (TObjectPtr<UUserWidget>* Found = WidgetCache.Find(WidgetClass))
	{
		Widget = *Found;
	}
	else
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
		Widget = CreateWidget<UUserWidget>(PC, WidgetClass);
		WidgetCache.Add(WidgetClass, Widget);
	}

	if (Widget && !Widget->IsInViewport())
	{
		Widget->AddToViewport();
	}

	return Widget;
}

void UUIManagerSubsystem::HideWidget(TSubclassOf<UUserWidget> WidgetClass)
{
	if (TObjectPtr<UUserWidget>* Found = WidgetCache.Find(WidgetClass))
	{
		if (*Found && (*Found)->IsInViewport())
		{
			(*Found)->RemoveFromParent();
		}
	}
}

void UUIManagerSubsystem::HideAll()
{
	for (auto& Pair : WidgetCache)
	{
		if (Pair.Value && Pair.Value->IsInViewport())
		{
			Pair.Value->RemoveFromParent();
		}
	}
}
