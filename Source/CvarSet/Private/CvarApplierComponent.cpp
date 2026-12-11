// Copyright (c) 2026. All Rights Reserved.

#include "CvarApplierComponent.h"

#include "CvarCollectionAsset.h"
#include "CvarSetLibrary.h"
#include "CvarSetModule.h"

UCvarApplierComponent::UCvarApplierComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	// Console variables are process-wide state, so this is never replicated.
	SetIsReplicatedByDefault(false);
}

void UCvarApplierComponent::BeginPlay()
{
	Super::BeginPlay();

	if (bApplyOnBeginPlay)
	{
		ApplyNow();
	}
}

FCvarApplyReport UCvarApplierComponent::ApplyNow()
{
	if (!Collection)
	{
		UE_LOG(LogCvarSet, Warning,
			TEXT("%s: no Cvar Collection assigned, nothing to apply."),
			*GetPathName());
		LastReport = FCvarApplyReport();
		OnCvarsApplied.Broadcast(LastReport);
		return LastReport;
	}

	LastReport = UCvarSetLibrary::ApplyCvarCollection(Collection, Priority, ApplyMode);
	OnCvarsApplied.Broadcast(LastReport);
	return LastReport;
}

int32 UCvarApplierComponent::ResetAppliedCvars()
{
	FCvarApplyReport Report;
	// Use this component's own priority so a later Apply Now is not blocked by a higher-priority revert.
	Report.Reset = UCvarSetLibrary::ResetAppliedCvars(Priority);

	LastReport = Report;
	OnCvarsApplied.Broadcast(LastReport);
	return Report.Reset;
}

void UCvarApplierComponent::SetCollection(UCvarCollectionAsset* InCollection, bool bApplyImmediately)
{
	Collection = InCollection;

	if (bApplyImmediately)
	{
		ApplyNow();
	}
}
