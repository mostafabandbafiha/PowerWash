#pragma once

#include "CoreMinimal.h"
#include "PowerWash/Tools/Tool.h"
#include "PressureWasherTool.generated.h"


class UNiagaraComponent;

UCLASS()
class APressureWasherTool : public ATool
{
	GENERATED_BODY()

public:
	APressureWasherTool();

	virtual void OnUsePressed() override;
	virtual void OnUseHeld(float DeltaTime) override;
	virtual void OnUseReleased() override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PressureWasher")
	TObjectPtr<UNiagaraComponent> SprayEffect;

	UPROPERTY(EditDefaultsOnly, Category = "PressureWasher")
	float WashTraceRange = 500.f;
};
