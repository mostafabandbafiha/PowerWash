#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PlacementGhost.generated.h"

// A translucent preview actor shown while placing a decoration. Spawned
// once by DecorationTool when a decoration is selected, moved every frame
// to follow the trace hit point - not destroyed/respawned per frame, that
// would be wasteful.
UCLASS()
class APlacementGhost : public AActor
{
	GENERATED_BODY()

public:
	APlacementGhost();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ghost")
	TObjectPtr<UStaticMeshComponent> GhostMesh;

	UFUNCTION(BlueprintCallable, Category = "Ghost")
	void SetGhostVisual(UStaticMesh* Mesh);

	// Swaps material to indicate whether the current position is a valid
	// placement spot.
	UFUNCTION(BlueprintCallable, Category = "Ghost")
	void SetValid(bool bValid, UMaterialInterface* ValidMaterial, UMaterialInterface* InvalidMaterial);
};
