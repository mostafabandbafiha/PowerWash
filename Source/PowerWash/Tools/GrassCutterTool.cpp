// GrassCutterTool.cpp
#include "PowerWash/Tools/GrassCutterTool.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DecalComponent.h"
#include "PowerWash/Gameplay/CuttableComponent.h"
#include "PowerWash/Player/MyCharacter.h"

AGrassCutterTool::AGrassCutterTool()
{
	PrimaryActorTick.bCanEverTick = true;

	BladeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BladeMesh"));
	BladeMesh->SetupAttachment(ToolMesh);
	BladeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	BladeCollision = CreateDefaultSubobject<USphereComponent>(TEXT("BladeCollision"));
	BladeCollision->SetupAttachment(ToolMesh);
	BladeCollision->SetSphereRadius(BladeRadius);
	BladeCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BladeCollision->SetCollisionResponseToAllChannels(ECR_Overlap);
	BladeCollision->SetGenerateOverlapEvents(true);
	BladeCollision->OnComponentBeginOverlap.AddDynamic(this, &AGrassCutterTool::OnBladeOverlap);

	CuttingIndicator = CreateDefaultSubobject<UDecalComponent>(TEXT("CuttingIndicator"));
	CuttingIndicator->SetupAttachment(ToolMesh);
	CuttingIndicator->DecalSize = FVector(BladeRadius, BladeRadius, 10.f);
	CuttingIndicator->SetVisibility(false); // hidden until equipped
	// Set your ghost material in the Blueprint's Details panel
}

void AGrassCutterTool::OnUsePressed()
{
	bIsActive = true;
	BladeCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void AGrassCutterTool::OnUseReleased()
{
	bIsActive = false;
	BladeCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AGrassCutterTool::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsActive)
	{
		BladeMesh->AddLocalRotation(FRotator(0.f, SpinSpeed * DeltaTime, 0.f));
	}

	UpdateIndicatorPosition();
}

void AGrassCutterTool::OnBladeOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor) return;

	if (UCuttableComponent* Cuttable = OtherActor->FindComponentByClass<UCuttableComponent>())
	{
		Cuttable->Cut();
	}
}

void AGrassCutterTool::UpdateIndicatorPosition()
{
	if (!GetWorld()) return;

	const FVector Start = BladeCollision->GetComponentLocation();
	const FVector End = Start - FVector(0.f, 0.f, GroundTraceDistance);

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	if (OwningCharacter)
	{
		Params.AddIgnoredActor(OwningCharacter.Get());
	}

	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		// Snapped to surface — show indicator and orient it to the hit normal
		CuttingIndicator->SetWorldLocation(Hit.Location);
		CuttingIndicator->SetWorldRotation(Hit.Normal.Rotation());
		CuttingIndicator->SetVisibility(true);
	}
	else
	{
		// No surface beneath blade — hide indicator
		CuttingIndicator->SetVisibility(false);
	}
}
