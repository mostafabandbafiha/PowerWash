#include "WashableComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/Actor.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

UWashableComponent::UWashableComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UWashableComponent::BeginPlay()
{
	Super::BeginPlay();

	TargetMeshComponent = GetOwner()->FindComponentByClass<UPrimitiveComponent>();
	if (!TargetMeshComponent) return;

	CleanMask = UKismetRenderingLibrary::CreateRenderTarget2D(this, MaskResolution, MaskResolution, RTF_R8);
	UKismetRenderingLibrary::ClearRenderTarget2D(this, CleanMask, FLinearColor::Black);

	if (BrushMaterial)
	{
		BrushMID = UMaterialInstanceDynamic::Create(BrushMaterial, this);
	}

	if (UMaterialInterface* BaseMat = TargetMeshComponent->GetMaterial(0))
	{
		SurfaceMID = TargetMeshComponent->CreateDynamicMaterialInstance(0, BaseMat);
		if (SurfaceMID)
		{
			SurfaceMID->SetTextureParameterValue(TEXT("CleanMask"), CleanMask);
		}
	}

	// Poll progress on a cheap interval rather than every tick - GetCleanedPercent
	// does a GPU readback, which is too slow to call every frame.
	GetWorld()->GetTimerManager().SetTimer(ProgressCheckTimerHandle, this, &UWashableComponent::CheckForFullyCleaned, 0.5f, true);
}

void UWashableComponent::PaintAtUV(const FVector2D& UV)
{
	if (!CleanMask || !BrushMID) return;

	BrushMID->SetVectorParameterValue(TEXT("BrushUV"), FLinearColor(UV.X, UV.Y, 0.f, 0.f));
	BrushMID->SetScalarParameterValue(TEXT("BrushRadius"), BrushRadius);

	UKismetRenderingLibrary::DrawMaterialToRenderTarget(this, CleanMask, BrushMID);
}

float UWashableComponent::GetCleanedPercent() const
{
	if (!CleanMask) return 0.f;

	TArray<FColor> Pixels;
	FTextureRenderTargetResource* Resource = CleanMask->GameThread_GetRenderTargetResource();
	if (!Resource) return 0.f;

	Resource->ReadPixels(Pixels);
	if (Pixels.Num() == 0) return 0.f;

	uint64 Total = 0;
	for (const FColor& Pixel : Pixels)
	{
		Total += Pixel.R;
	}

	return static_cast<float>(Total) / (Pixels.Num() * 255.0);
}

void UWashableComponent::CheckForFullyCleaned()
{
	if (bHasFiredEvent) return;

	if (GetCleanedPercent() > 0.8f)
	{
		bHasFiredEvent = true;
		GetWorld()->GetTimerManager().ClearTimer(ProgressCheckTimerHandle); // no need to keep polling once done
		OnFullyCleaned.Broadcast();
		PlayDoneEffect();
	}
}

void UWashableComponent::PlayDoneEffect()
{
	BlinkElapsed = 0.f;
	GetWorld()->GetTimerManager().SetTimer(BlinkTimerHandle, this, &UWashableComponent::TickBlink, 0.02f, true);
}

void UWashableComponent::TickBlink()
{
	BlinkElapsed += 0.02f;

	if (BlinkElapsed >= BlinkDuration)
	{
		GetWorld()->GetTimerManager().ClearTimer(BlinkTimerHandle);
		if (SurfaceMID)
		{
			SurfaceMID->SetScalarParameterValue(GlowParameterName, 0.f);
		}
		return;
	}

	// Simple sine pulse, 0 to 1 and back, repeating for BlinkDuration seconds.
	const float Value = (FMath::Sin(BlinkElapsed * BlinkSpeed * 2.f * PI) * 0.5f) + 0.5f;

	if (SurfaceMID)
	{
		SurfaceMID->SetScalarParameterValue(GlowParameterName, Value);
	}
}