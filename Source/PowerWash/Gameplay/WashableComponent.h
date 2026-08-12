#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WashableComponent.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPrimitiveComponent;
class UTextureRenderTarget2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFullyCleaned);

// Attach this to any Actor whose mesh should be paintably washable. Owns a
// Render Target that acts as a per-pixel "clean mask" - wherever you
// spray, a soft white circle gets stamped onto the mask at that UV
// location, and the object's material reads the mask to reveal the REAL
// clean texture underneath, only where you've actually sprayed.
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class UWashableComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWashableComponent();

	UPROPERTY(EditAnywhere, Category = "Washable")
	int32 MaskResolution = 512;

	// Must expose Vector param "BrushUV" and Scalar param "BrushRadius".
	UPROPERTY(EditAnywhere, Category = "Washable")
	TObjectPtr<UMaterialInterface> BrushMaterial;

	UPROPERTY(EditAnywhere, Category = "Washable")
	float BrushRadius = 0.06f;

	UPROPERTY(BlueprintAssignable, Category = "Washable")
	FOnFullyCleaned OnFullyCleaned;

	UFUNCTION(BlueprintCallable, Category = "Washable")
	void PaintAtUV(const FVector2D& UV);

	// Slow - reads pixels back from the GPU. Only call occasionally (e.g. a
	// 0.5s timer), never every tick.
	UFUNCTION(BlueprintCallable, Category = "Washable")
	float GetCleanedPercent() const;

	UFUNCTION(BlueprintCallable, Category = "Washable")
	void CheckForFullyCleaned();

	// Name of a Scalar Parameter on your surface material that controls a
	// glow/emissive boost. Add this parameter in M_WashableSurface, wire it
	// into Emissive Color (e.g. multiplied by a bright color), and this
	// component will pulse it automatically when fully cleaned.
	UPROPERTY(EditAnywhere, Category = "Washable|Done Effect")
	FName GlowParameterName = TEXT("GlowIntensity");

	UPROPERTY(EditAnywhere, Category = "Washable|Done Effect")
	float BlinkDuration = 1.5f;

	// Roughly how many blink cycles happen per second - higher = faster flicker.
	UPROPERTY(EditAnywhere, Category = "Washable|Done Effect")
	float BlinkSpeed = 6.f;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TObjectPtr<UTextureRenderTarget2D> CleanMask;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BrushMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> SurfaceMID;

	UPROPERTY()
	TObjectPtr<UPrimitiveComponent> TargetMeshComponent;

	bool bHasFiredEvent = false;

	FTimerHandle ProgressCheckTimerHandle;
	FTimerHandle BlinkTimerHandle;
	float BlinkElapsed = 0.f;

	void PlayDoneEffect();
	void TickBlink();
};