// Copyright (c) 2026. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"

#include "CvarSetTypes.h"

#include "CvarApplierComponent.generated.h"

class UCvarCollectionAsset;

/** Fired after every apply or reset pass, carrying the report so Blueprint can react to the result. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCvarAppliedSignature, const FCvarApplyReport&, Report);

/**
 * Applies a cvar collection when the owning actor starts play, and on demand afterwards.
 * Drop it on any actor, or use ACvarApplier which already has one.
 *
 * A scene component (not a bare UActorComponent) so it can be attached to the actor root and picked
 * in the level viewport when it is added to a Blueprint by hand.
 */
UCLASS(ClassGroup = (CvarSet), meta = (BlueprintSpawnableComponent, DisplayName = "Cvar Applier"))
class CVARSET_API UCvarApplierComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UCvarApplierComponent();

	/** The variables to apply. Must be set, otherwise BeginPlay does nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CvarSet")
	TObjectPtr<UCvarCollectionAsset> Collection;

	/** Apply the collection automatically in BeginPlay. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CvarSet")
	bool bApplyOnBeginPlay = true;

	/** How strongly to write the values. "Code" wins over every ini section. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CvarSet")
	ECvarSetPriority Priority = ECvarSetPriority::ProjectSetting;

	/**
	 * What to do with values this plugin applied earlier.
	 * Apply Only writes the collection and leaves everything else alone.
	 * Reset Previous Then Apply first reverts every cvar the plugin ever wrote to its pre-plugin value,
	 * which is what you want when switching presets so nothing from the old one lingers.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CvarSet")
	ECvarApplyMode ApplyMode = ECvarApplyMode::ApplyOnly;

	/** Result of the last apply pass. Handy in a packaged build: print it to the log or draw it on screen. */
	UPROPERTY(BlueprintReadOnly, Transient, Category = "CvarSet")
	FCvarApplyReport LastReport;

	/** Broadcast after Apply Now / Reset Now finishes. Bind it in Blueprint instead of polling LastReport. */
	UPROPERTY(BlueprintAssignable, Category = "CvarSet")
	FCvarAppliedSignature OnCvarsApplied;

	/** Applies the current collection right now and stores the result in LastReport. */
	UFUNCTION(BlueprintCallable, Category = "CvarSet", meta = (DisplayName = "Apply Now"))
	FCvarApplyReport ApplyNow();

	/**
	 * Puts every cvar this plugin wrote back to its pre-plugin value and returns how many were restored.
	 * This is "give me back the engine's own settings"; it does not touch cvars the plugin never wrote.
	 */
	UFUNCTION(BlueprintCallable, Category = "CvarSet", meta = (DisplayName = "Reset Applied Cvars"))
	int32 ResetAppliedCvars();

	/** Swap the collection at runtime, optionally applying it immediately. */
	UFUNCTION(BlueprintCallable, Category = "CvarSet", meta = (DisplayName = "Set Collection"))
	void SetCollection(UCvarCollectionAsset* InCollection, bool bApplyImmediately = false);

	virtual void BeginPlay() override;
};
