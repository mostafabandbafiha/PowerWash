// DayNightManager.cpp
#include "PowerWash/Gameplay/DayNightManager.h"
#include "Components/DirectionalLightComponent.h"

ADayNightManager::ADayNightManager()
{
	PrimaryActorTick.bCanEverTick = false;
	SunLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("SunLight"));
	RootComponent = SunLight;
}

void ADayNightManager::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateSunRotation();
}

void ADayNightManager::SetTimeOfDay(float NewHours)
{
	TimeOfDayHours = FMath::Fmod(FMath::Max(NewHours, 0.f), 24.f);
	UpdateSunRotation();

	// Anything listening (lamps, etc.) gets notified here.
	OnTimeOfDayChanged.Broadcast(TimeOfDayHours);
}

void ADayNightManager::UpdateSunRotation()
{
	if (!SunLight) return;
	const float PitchDegrees = (TimeOfDayHours / 24.f) * 360.f - 90.f;
	SunLight->SetWorldRotation(FRotator(PitchDegrees, YawDegrees, 0.f));
}
