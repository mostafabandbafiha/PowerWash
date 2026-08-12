#include "PowerWash/Gameplay/TrashCanComponent.h"

void UTrashCanComponent::NotifyItemDeposited()
{
	ItemsDeposited++;
	// Hook a UI update, a sound, a score increment, etc. here later.
}
