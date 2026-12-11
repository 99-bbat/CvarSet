// Copyright (c) 2026. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "CvarSetTypes.h"

#include "CvarApplier.generated.h"

class UCvarApplierComponent;
class UCvarCollectionAsset;

/**
 * Drop this in a level, point its Cvar Applier component at a Cvar Collection asset, and the
 * collection is applied when play starts - in the editor, in PIE and in a packaged build alike.
 *
 * Subclass it in Blueprint if you want to toggle collections per game state; the Apply Now node is
 * exposed there too.
 */
UCLASS(Blueprintable, BlueprintType, meta = (DisplayName = "Cvar Applier"),
	hidecategories = (Physics, Collision, Replication, Input, LOD, Mobile, Rendering))
class CVARSET_API ACvarApplier : public AActor
{
	GENERATED_BODY()

public:
	ACvarApplier();

	/** Holds the collection and applies it in BeginPlay. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CvarSet")
	TObjectPtr<UCvarApplierComponent> CvarApplierComponent;

	/** Applies the assigned collection on demand. Same as applying on the component. */
	UFUNCTION(BlueprintCallable, Category = "CvarSet", meta = (DisplayName = "Apply Now"))
	FCvarApplyReport ApplyNow();

	/** Puts every cvar written by this plugin back to its pre-plugin value. Same as on the component. */
	UFUNCTION(BlueprintCallable, Category = "CvarSet", meta = (DisplayName = "Reset Applied Cvars"))
	int32 ResetAppliedCvars();

	/** Shortcut so a Blueprint can swap collections without touching the component. */
	UFUNCTION(BlueprintCallable, Category = "CvarSet", meta = (DisplayName = "Set Collection And Apply"))
	void SetCollectionAndApply(UCvarCollectionAsset* InCollection);
};
