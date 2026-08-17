#include "PowerWash/Core/MenuCameraSpawnPoint.h"
#include "Components/ArrowComponent.h"

AMenuCameraSpawnPoint::AMenuCameraSpawnPoint()
{
	PrimaryActorTick.bCanEverTick = false;

	PreviewArrow = CreateDefaultSubobject<UArrowComponent>(TEXT("PreviewArrow"));
	RootComponent = PreviewArrow;

#if WITH_EDITORONLY_DATA
	PreviewArrow->ArrowSize = 2.f;
	PreviewArrow->SetIsVisualizationComponent(true);
#endif
}