#include "PowerWash/Gameplay/CuttableComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "NiagaraFunctionLibrary.h"

UCuttableComponent::UCuttableComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCuttableComponent::Cut()
{
	// Guard against being cut multiple times while the blade's collision
	// volume is still overlapping it on subsequent frames/overlap events.
	if (bHasBeenCut) return;
	bHasBeenCut = true;

	AActor* Owner = GetOwner();
	if (!Owner) return;

	if (CutEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, CutEffect, Owner->GetActorLocation());
	}

	if (UStaticMeshComponent* MeshComp = Owner->FindComponentByClass<UStaticMeshComponent>())
	{
		if (CutMesh)
		{
			MeshComp->SetStaticMesh(CutMesh);
		}
		else if (bDestroyOnCut)
		{
			OnCut.Broadcast();
			Owner->Destroy();
			return; // Owner is gone - nothing more to do
		}
		else
		{
			// No cut mesh and not destroying - fall back to just hiding it.
			MeshComp->SetVisibility(false, true);
			MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}

	OnCut.Broadcast();
}
