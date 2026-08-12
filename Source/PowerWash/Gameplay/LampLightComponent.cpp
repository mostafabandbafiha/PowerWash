// LampLightComponent.cpp
#include "PowerWash/Gameplay/LampLightComponent.h"
#include "PowerWash/Gameplay/DayNightManager.h"
#include "Components/LightComponent.h"
#include "Kismet/GameplayStatics.h"

ULampLightComponent::ULampLightComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void ULampLightComponent::BeginPlay()
{
	Super::BeginPlay();

	if (AActor* Owner = GetOwner())
	{
		TargetLight = Owner->FindComponentByClass<ULightComponent>();
	}

	if (AActor* ManagerActor = UGameplayStatics::GetActorOfClass(GetWorld(), ADayNightManager::StaticClass()))
	{
		CachedManager = Cast<ADayNightManager>(ManagerActor);
	}

	if (CachedManager.IsValid())
	{
		CachedManager->OnTimeOfDayChanged.AddDynamic(this, &ULampLightComponent::OnTimeOfDayChanged);
		ApplyLightState(CachedManager->GetTimeOfDay());
	}
}

void ULampLightComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (CachedManager.IsValid())
	{
		CachedManager->OnTimeOfDayChanged.RemoveDynamic(this, &ULampLightComponent::OnTimeOfDayChanged);
	}
	Super::EndPlay(EndPlayReason);
}

void ULampLightComponent::OnTimeOfDayChanged(float NewHours)
{
	ApplyLightState(NewHours);
}

float ULampLightComponent::ComputeNightAlpha(float Hours) const
{
	// T = hours elapsed since night started, wrapped into [0, 24)
	const float T = FMath::Fmod(Hours - NightStartHour + 24.f, 24.f);
	const float NightDuration = FMath::Fmod(NightEndHour - NightStartHour + 24.f, 24.f);

	if (T < FadeDuration)
	{
		// Fading in, just after night start
		return FMath::Clamp(T / FadeDuration, 0.f, 1.f);
	}
	if (T < NightDuration - FadeDuration)
	{
		// Fully night
		return 1.f;
	}
	if (T < NightDuration)
	{
		// Fading out, just before night end
		return FMath::Clamp((NightDuration - T) / FadeDuration, 0.f, 1.f);
	}
	// Fully day
	return 0.f;
}

void ULampLightComponent::ApplyLightState(float Hours)
{
	if (!TargetLight) return;

	const float Alpha = ComputeNightAlpha(Hours);
	TargetLight->SetIntensity(FMath::Lerp(DayIntensity, NightIntensity, Alpha));
	TargetLight->SetVisibility(Alpha > KINDA_SMALL_NUMBER);
}
