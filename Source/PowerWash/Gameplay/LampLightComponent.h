// LampLightComponent.h
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LampLightComponent.generated.h"

class ULightComponent;
class ADayNightManager;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ULampLightComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULampLightComponent();

	UPROPERTY(EditDefaultsOnly, Category = "Lamp")
	TObjectPtr<ULightComponent> TargetLight;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	

	UPROPERTY(EditAnywhere, Category = "Lamp")
	float NightIntensity = 5000.f;

	UPROPERTY(EditAnywhere, Category = "Lamp")
	float DayIntensity = 0.f;

	UPROPERTY(EditAnywhere, Category = "Lamp", meta = (ClampMin = "0", ClampMax = "24"))
	float NightStartHour = 19.f;

	UPROPERTY(EditAnywhere, Category = "Lamp", meta = (ClampMin = "0", ClampMax = "24"))
	float NightEndHour = 6.f;

	// How many in-game hours the fade takes, on each end of the night window.
	// Keep this well under half the night's duration or the fade-in/out will overlap.
	UPROPERTY(EditAnywhere, Category = "Lamp", meta = (ClampMin = "0.01", ClampMax = "6"))
	float FadeDuration = 1.f;

	UFUNCTION()
	void OnTimeOfDayChanged(float NewHours);

	void ApplyLightState(float Hours);
	float ComputeNightAlpha(float Hours) const;

	TWeakObjectPtr<ADayNightManager> CachedManager;
};
