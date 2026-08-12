#pragma once

#include "CoreMinimal.h"
#include "PowerWash/Tools/Tool.h"
#include "DecorationTool.generated.h"



class APlacementGhost;
class UStaticMesh;
class UTexture2D;

// One entry in a decoration tool's catalog - what a decoration picker
// panel iterates over to build its list/thumbnails, and what
// CycleNext/CyclePrevious step through.
USTRUCT(BlueprintType)
struct FDecorationCatalogEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Decoration")
	TSubclassOf<AActor> DecorationClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Decoration")
	TObjectPtr<UStaticMesh> PreviewMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Decoration")
	FText DisplayName;

	// Optional - only needed if the panel shows 2D icons rather than
	// rendering PreviewMesh directly (e.g. via a SceneCapture thumbnail).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Decoration")
	TObjectPtr<UTexture2D> Icon;
};

UCLASS()
class ADecorationTool : public ATool
{
	GENERATED_BODY()

public:
	ADecorationTool();

	// Called by UI once the player picks a decoration to place. Passing a
	// null class clears the selection (cancels placement mode). Prefer
	// CycleNext/CyclePrevious below when driving selection from the
	// catalog - this is the lower-level entry point they call internally,
	// but it's still here directly for a one-off UI pick (e.g. clicking a
	// specific thumbnail rather than stepping through in order).
	UFUNCTION(BlueprintCallable, Category = "Decoration")
	void SelectDecoration(TSubclassOf<AActor> NewDecorationClass, UStaticMesh* PreviewMesh);

	// Designer-configured list of everything this tool can place. A
	// decoration side panel should read this (via GetCatalogCount /
	// GetCatalogEntry) to build its display, and call CycleNext/
	// CyclePrevious to change the active selection - it shouldn't need to
	// know about SelectDecoration's raw class+mesh signature at all.
	UPROPERTY(EditDefaultsOnly, Category = "Decoration|Catalog")
	TArray<FDecorationCatalogEntry> DecorationCatalog;

	// Steps to the next/previous catalog entry (wrapping around at either
	// end) and immediately calls SelectDecoration for it, so the ghost
	// updates right away. No-ops if the catalog is empty.
	UFUNCTION(BlueprintCallable, Category = "Decoration|Catalog")
	void CycleNext();

	UFUNCTION(BlueprintCallable, Category = "Decoration|Catalog")
	void CyclePrevious();

	// INDEX_NONE (-1) until the first CycleNext/CyclePrevious call - the
	// panel should treat that as "nothing highlighted yet" rather than
	// assuming entry 0 is selected by default.
	UFUNCTION(BlueprintPure, Category = "Decoration|Catalog")
	int32 GetCurrentCatalogIndex() const { return CurrentCatalogIndex; }

	UFUNCTION(BlueprintPure, Category = "Decoration|Catalog")
	int32 GetCatalogCount() const { return DecorationCatalog.Num(); }

	// Returns false (and leaves OutEntry untouched) for an out-of-range
	// Index, so a Blueprint loop building the panel can safely iterate
	// 0..GetCatalogCount()-1 without a separate bounds check each time.
	UFUNCTION(BlueprintPure, Category = "Decoration|Catalog")
	bool GetCatalogEntry(int32 Index, FDecorationCatalogEntry& OutEntry) const;

	virtual void OnUsePressed() override;
	virtual void OnUnequip() override;
	virtual void Tick(float DeltaTime) override;
	virtual void OnRotateInput(float StepDirection, bool bSnapModifierHeld) override;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Decoration")
	float PlacementRange = 400.f;

	// Half-extent of the box used to check whether the current spot is
	// already occupied. Tune to roughly match your decorations' sizes, or
	// make this per-decoration later if needed.
	UPROPERTY(EditDefaultsOnly, Category = "Decoration")
	FVector ValidityCheckExtent = FVector(20.f, 20.f, 20.f);

	UPROPERTY(EditDefaultsOnly, Category = "Decoration")
	TObjectPtr<UMaterialInterface> ValidGhostMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Decoration")
	TObjectPtr<UMaterialInterface> InvalidGhostMaterial;

	// Degrees per manual rotation step (R press or one wheel notch)
	// when Shift is NOT held.
	UPROPERTY(EditDefaultsOnly, Category = "Decoration|Rotation")
	float FreeRotateStepDegrees = 1.f;

	// Grid size for snap-rotation (Shift held) - always advances/retreats
	// to the next multiple of this value in the direction pressed, e.g.
	// 5 degrees -> 15 going forward, 5 degrees -> 0 going backward.
	UPROPERTY(EditDefaultsOnly, Category = "Decoration|Rotation")
	float SnapRotateIncrementDegrees = 15.f;

private:
	UPROPERTY()
	TSubclassOf<AActor> SelectedDecorationClass;

	UPROPERTY()
	TObjectPtr<APlacementGhost> CurrentGhost;

	bool bCurrentPlacementValid = false;

	// Manual yaw applied around the ghost's own resting axis (i.e. around
	// the surface normal, on top of the surface-alignment rotation) -
	// this is what R/mouse-wheel actually change. Rotation is deliberately
	// restricted to this single axis; the ghost never rolls or pitches
	// independent of the surface it's resting on.
	float GhostYawOffsetDegrees = 0.f;

	// INDEX_NONE until the first cycle - see GetCurrentCatalogIndex above.
	int32 CurrentCatalogIndex = INDEX_NONE;

	void UpdateGhost();
	void DestroyGhost();
	void ApplyCatalogSelection();
};