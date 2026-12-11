// Copyright (c) 2026. All Rights Reserved.

#include "CvarApplier.h"

#include "CvarApplierComponent.h"
#include "CvarSetTypes.h"

ACvarApplier::ACvarApplier()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	// The applier is the root: it has no visual, so there is no reason to put a scene root above it,
	// and keeping it as the root means it shows up as the actor's transform in the level.
	CvarApplierComponent = CreateDefaultSubobject<UCvarApplierComponent>(TEXT("CvarApplier"));
	CvarApplierComponent->SetMobility(EComponentMobility::Movable);
	RootComponent = CvarApplierComponent;
}

FCvarApplyReport ACvarApplier::ApplyNow()
{
	return CvarApplierComponent ? CvarApplierComponent->ApplyNow() : FCvarApplyReport();
}

int32 ACvarApplier::ResetAppliedCvars()
{
	return CvarApplierComponent ? CvarApplierComponent->ResetAppliedCvars() : 0;
}

void ACvarApplier::SetCollectionAndApply(UCvarCollectionAsset* InCollection)
{
	if (CvarApplierComponent)
	{
		CvarApplierComponent->SetCollection(InCollection, /*bApplyImmediately*/ true);
	}
}
