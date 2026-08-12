// Fill out your copyright notice in the Description page of Project Settings.


#include "PowerWash/Gameplay/TrashItemComponent.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

UTrashItemComponent::UTrashItemComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UTrashItemComponent::NotifyGrabbed()
{
	// Being grabbed again cancels any pending freeze - you don't want the
	// item to go rigid mid-carry just because a timer from a previous drop
	// happened to fire.
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(SettleTimerHandle);
	}

	if (UPrimitiveComponent* Prim = GetOwner()->FindComponentByClass<UPrimitiveComponent>())
	{
		if (!Prim->IsSimulatingPhysics())
		{
			Prim->SetSimulatePhysics(true);
		}
	}
}

void UTrashItemComponent::NotifyDropped()
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().SetTimer(SettleTimerHandle, this, &UTrashItemComponent::FreezePhysics, SettleDelay, false);
	}
}

void UTrashItemComponent::FreezePhysics()
{
	if (UPrimitiveComponent* Prim = GetOwner()->FindComponentByClass<UPrimitiveComponent>())
	{
		Prim->SetSimulatePhysics(false);
	}
}