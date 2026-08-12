#include "PowerWash/Tools/Tool.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "PowerWash/Player/MyCharacter.h"


ATool::ATool()
{
	// Tools don't tick on their own - OnUseHeld is called explicitly by
	// MyCharacter's Tick only while equipped AND the use button is held.
	// No reason to burn a Tick call every frame for an unequipped/idle tool.
	PrimaryActorTick.bCanEverTick = false;

	ToolRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ToolRoot"));
	RootComponent = ToolRoot;

	ToolMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ToolMesh"));
	ToolMesh->SetupAttachment(ToolRoot);
	// Held tools shouldn't physically collide with the world (would push
	// the player around or get stuck on geometry as you walk).
	ToolMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ATool::OnEquip(AMyCharacter* NewOwningCharacter)
{
	OwningCharacter = NewOwningCharacter;
}

void ATool::OnUnequip()
{
	OwningCharacter = nullptr;
}

void ATool::OnUsePressed()
{
	// Base does nothing - override in subclasses.
}

void ATool::OnUseHeld(float DeltaTime)
{
	// Base does nothing - override in subclasses.
}

void ATool::OnUseReleased()
{
	// Base does nothing - override in subclasses.
}

void ATool::OnLookInputWhileLocked(const FVector2D& LookDelta)
{
	// Base does nothing - override in subclasses.
}

void ATool::OnRotateInput(float StepDirection, bool bSnapModifierHeld)
{
	// Base does nothing - override in subclasses.
}

void ATool::PlayToolMontage(UAnimMontage* Montage)
{
	if (!Montage || !OwningCharacter) return;

	if (USkeletalMeshComponent* Mesh = OwningCharacter->GetMesh())
	{
		if (UAnimInstance* AnimInst = Mesh->GetAnimInstance())
		{
			AnimInst->Montage_Play(Montage);
		}
	}
}