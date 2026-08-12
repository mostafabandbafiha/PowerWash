// GrassCutterTool.h
#pragma once

#include "CoreMinimal.h"
#include "PowerWash/Tools/Tool.h"
#include "GrassCutterTool.generated.h"

class USphereComponent;
class UDecalComponent;

UCLASS()
class AGrassCutterTool : public ATool
{
	GENERATED_BODY()

public:
	AGrassCutterTool();

	virtual void OnUsePressed() override;
	virtual void OnUseReleased() override;
	virtual void Tick(float DeltaTime) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GrassCutter")
	TObjectPtr<UStaticMeshComponent> BladeMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GrassCutter")
	TObjectPtr<USphereComponent> BladeCollision;

	// Visual indicator: projects onto ground/surfaces to show cutting area
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GrassCutter")
	TObjectPtr<UDecalComponent> CuttingIndicator;

	UPROPERTY(EditDefaultsOnly, Category = "GrassCutter")
	float SpinSpeed = 1080.f;

	UPROPERTY(EditDefaultsOnly, Category = "GrassCutter")
	float BladeRadius = 40.f;

	// How far down to trace for ground beneath the blade
	UPROPERTY(EditDefaultsOnly, Category = "GrassCutter")
	float GroundTraceDistance = 100.f;

private:
	bool bIsActive = false;

	UFUNCTION()
	void OnBladeOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void UpdateIndicatorPosition();
};
