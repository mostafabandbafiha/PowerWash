// DayNightManager.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DayNightManager.generated.h"

class UDirectionalLightComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTimeOfDayChanged, float, NewHours);

UCLASS()
class ADayNightManager : public AActor
{
	GENERATED_BODY()

public:
	ADayNightManager();

	UFUNCTION(BlueprintCallable, Category = "DayNight")
	void SetTimeOfDay(float NewHours);

	UFUNCTION(BlueprintPure, Category = "DayNight")
	float GetTimeOfDay() const { return TimeOfDayHours; }

	// Lamps (or anything else) subscribe to this instead of polling every tick.
	UPROPERTY(BlueprintAssignable, Category = "DayNight")
	FOnTimeOfDayChanged OnTimeOfDayChanged;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DayNight", meta = (ClampMin = "0", ClampMax = "24"))
	float TimeOfDayHours = 12.f;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "DayNight")
	TObjectPtr<UDirectionalLightComponent> SunLight;

	UPROPERTY(EditAnywhere, Category = "DayNight")
	float YawDegrees = 0.f;

	void UpdateSunRotation();
};
