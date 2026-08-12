#include "PressureWasherTool.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "PowerWash/Player/MyCharacter.h"
#include "NiagaraComponent.h"
#include "PowerWash/Gameplay/WashableComponent.h"
#include "Components/DecalComponent.h"


APressureWasherTool::APressureWasherTool()
{
	SprayEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("SprayEffect"));
	SprayEffect->SetupAttachment(ToolMesh);
	SprayEffect->bAutoActivate = false;
	SprayEffect->SetUsingAbsoluteRotation(true);
}

void APressureWasherTool::OnUsePressed()
{
	if (SprayEffect) SprayEffect->Activate(true);
}

void APressureWasherTool::OnUseReleased()
{
	if (SprayEffect) SprayEffect->Deactivate();
}

void APressureWasherTool::OnUseHeld(float DeltaTime)
{
	if (!OwningCharacter) return;

	UCameraComponent* Camera = OwningCharacter->GetFirstPersonCamera();
	if (!Camera) return;

	const FVector Start = Camera->GetComponentLocation();
	const FVector End = Start + Camera->GetForwardVector() * WashTraceRange;

	if (SprayEffect)
	{
		SprayEffect->SetWorldRotation(Camera->GetComponentRotation());
	}

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(OwningCharacter);
	Params.AddIgnoredActor(this);
	Params.bTraceComplex = true;
	Params.bReturnFaceIndex = true;

	if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("Hit Component: %s, FaceIndex: %d"),
		Hit.Component.IsValid() ? *Hit.Component->GetName() : TEXT("NULL"),
		Hit.FaceIndex);

	UWashableComponent* Washable = Hit.GetActor() ? Hit.GetActor()->FindComponentByClass<UWashableComponent>() : nullptr;
	if (!Washable) return;

	FVector2D HitUV;
	if (UGameplayStatics::FindCollisionUV(Hit, 0, HitUV))
	{
		UE_LOG(LogTemp, Warning, TEXT("UV FOUND: %f, %f"), HitUV.X, HitUV.Y);
		Washable->PaintAtUV(HitUV);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("FindCollisionUV still failed"));
	}
}