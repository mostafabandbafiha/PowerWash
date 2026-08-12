#include "PowerWash/Gameplay/PlacementGhost.h"
#include "Components/StaticMeshComponent.h"

APlacementGhost::APlacementGhost()
{
	PrimaryActorTick.bCanEverTick = false; // DecorationTool drives its position/state explicitly, no need for its own Tick

	GhostMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GhostMesh"));
	RootComponent = GhostMesh;

	// A ghost preview should never physically block or be hit by traces -
	// it's purely visual.
	GhostMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void APlacementGhost::SetGhostVisual(UStaticMesh* Mesh)
{
	if (GhostMesh)
	{
		GhostMesh->SetStaticMesh(Mesh);
	}
}

void APlacementGhost::SetValid(bool bValid, UMaterialInterface* ValidMaterial, UMaterialInterface* InvalidMaterial)
{
	UMaterialInterface* MatToUse = bValid ? ValidMaterial : InvalidMaterial;
	if (GhostMesh && MatToUse)
	{
		const int32 NumMaterials = GhostMesh->GetNumMaterials();
		for (int32 i = 0; i < NumMaterials; ++i)
		{
			GhostMesh->SetMaterial(i, MatToUse);
		}
	}
}
