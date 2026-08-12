#pragma once

#include "CoreMinimal.h"
#include "PowerWash/Tools/Tool.h"
#include "ScissorTool.generated.h"


class ACameraActor;
class UPrecisionCuttableComponent;
class UDecalComponent;
class UMaterialInterface;

UCLASS()
class AScissorTool : public ATool
{
	GENERATED_BODY()

public:
	AScissorTool();

	virtual void OnUsePressed() override;
	virtual void OnLookInputWhileLocked(const FVector2D& LookDelta) override;
	virtual void OnUnequip() override;
	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;
	UPROPERTY(EditDefaultsOnly, Category = "ScissorTool")
	float DetectRange = 300.f;

	// How much dragging (mouse Y) moves the marker along the stem, 0-1 per
	// unit of input - tune to taste.
	UPROPERTY(EditDefaultsOnly, Category = "ScissorTool")
	float DragSpeed = 0.01f;

	UPROPERTY(EditDefaultsOnly, Category = "ScissorTool")
	float CameraBlendTime = 0.4f;

	// How far the focus camera sits from the plant once zoomed in. The
	// focus camera doesn't teleport to some arbitrary fixed offset - it
	// dollies in ALONG THE SAME LINE the player's own camera was already
	// looking from, just closer, so it reads as "zooming in on the plant"
	// rather than "cutting to a different camera somewhere else."
	UPROPERTY(EditDefaultsOnly, Category = "ScissorTool")
	float FocusDistance = 120.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ScissorTool")
	TObjectPtr<UStaticMeshComponent> CutMarkerMesh;

	// Decal that projects the cut-height indicator directly onto the
	// plant's surface, aimed from the focus camera's own viewpoint - this
	// is what actually "traces" the mesh regardless of its shape/radius,
	// unlike a floating marker mesh which only ever looked right for the
	// exact shape it was modeled for. CutMarkerMesh above is now optional;
	// leave it unassigned if the decal alone reads clearly enough.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ScissorTool")
	TObjectPtr<UDecalComponent> CutMarkerDecal;

	UPROPERTY(EditDefaultsOnly, Category = "ScissorTool")
	TObjectPtr<UMaterialInterface> CutMarkerDecalMaterial;

	// Half-extents of the decal box. X = projection depth (must be bigger
	// than the stem's radius on BOTH sides, since the box is centered on
	// the surface hit point and needs to actually reach through the mesh
	// to paint it - too small and nothing will render). Y = width across
	// the stem. Z = height of the highlighted band. Tune per your plant's
	// actual thickness; the placeholder cylinder will need different
	// values than a real, thinner plant stem.
	UPROPERTY(EditDefaultsOnly, Category = "ScissorTool")
	FVector CutMarkerDecalSize = FVector(40.f, 30.f, 10.f);

private:
	UPROPERTY()
	TObjectPtr<UPrecisionCuttableComponent> FocusedPlant;

	UPROPERTY()
	TObjectPtr<ACameraActor> FocusCameraActor;

	float CurrentHeightFraction = 0.5f;
	bool bIsFocused = false;

	void TryStartFocus();
	void ConfirmAndExitFocus();
	void ExitFocus();
	void UpdateMarkerTransform();
	void UpdateCutMarkerDecal(const FVector& MarkerLocation);
};