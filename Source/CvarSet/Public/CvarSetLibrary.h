// Copyright (c) 2026. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "CvarSetTypes.h"

#include "CvarSetLibrary.generated.h"

class UCvarCollectionAsset;

/**
 * Applies console variables from C++ / Blueprint.
 *
 * Unlike typing a command into the console, this goes straight to IConsoleManager and sets a proper
 * set-priority, so it works in Shipping builds (console input for cheat-flagged cvars is restricted
 * there) and it works for cvars that are not exposed to the console at all.
 */
UCLASS()
class CVARSET_API UCvarSetLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Applies every enabled entry of the collection. Safe to call more than once.
	 * Returns a report so a packaged build can be diagnosed from a log line instead of guessing.
	 * @param Mode ResetFirst reverts everything this plugin wrote before, then writes the collection.
	 */
	UFUNCTION(BlueprintCallable, Category = "CvarSet", meta = (DisplayName = "Apply Cvar Collection"))
	static FCvarApplyReport ApplyCvarCollection(UCvarCollectionAsset* Collection,
		ECvarSetPriority Priority = ECvarSetPriority::ProjectSetting,
		ECvarApplyMode Mode = ECvarApplyMode::ApplyOnly);

	/** Applies the entries of an array directly, without needing an asset. */
	UFUNCTION(BlueprintCallable, Category = "CvarSet", meta = (DisplayName = "Apply Cvar Entries"))
	static FCvarApplyReport ApplyCvarEntries(const TArray<FCvarEntry>& Entries,
		ECvarSetPriority Priority = ECvarSetPriority::ProjectSetting,
		ECvarApplyMode Mode = ECvarApplyMode::ApplyOnly);

	/**
	 * Puts every cvar this plugin has ever written back to the value it had before the plugin first
	 * touched it, and returns how many were restored.
	 *
	 * This is the manual version of ECvarApplyMode::ResetFirst: "give me back the engine's own
	 * settings". Cvars the plugin never wrote are untouched.
	 *
	 * Priority must match whatever you use to apply afterwards. Restoring through a higher priority
	 * than the next write will leave the cvar locked at the higher one and the next apply is ignored.
	 */
	UFUNCTION(BlueprintCallable, Category = "CvarSet", meta = (DisplayName = "Reset Applied Cvars"))
	static int32 ResetAppliedCvars(ECvarSetPriority Priority = ECvarSetPriority::ProjectSetting);

	/** Number of cvars this plugin is currently "holding" (writable ones it has set at least once). */
	UFUNCTION(BlueprintPure, Category = "CvarSet", meta = (DisplayName = "Get Applied Cvar Count"))
	static int32 GetAppliedCvarCount();

	/** Sets one console variable. Returns false when the variable does not exist, or when it was written but a higher-priority source kept its own value. */
	UFUNCTION(BlueprintCallable, Category = "CvarSet", meta = (DisplayName = "Set Cvar"))
	static bool SetCvar(const FString& Name, const FString& Value, ECvarSetPriority Priority = ECvarSetPriority::ProjectSetting);

	/** Current value as text, or an empty string when the variable does not exist. */
	UFUNCTION(BlueprintPure, Category = "CvarSet", meta = (DisplayName = "Get Cvar"))
	static FString GetCvar(const FString& Name);

	UFUNCTION(BlueprintPure, Category = "CvarSet", meta = (DisplayName = "Does Cvar Exist"))
	static bool DoesCvarExist(const FString& Name);
};
