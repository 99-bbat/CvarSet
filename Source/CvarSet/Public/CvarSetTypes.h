// Copyright (c) 2026. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "CvarSetTypes.generated.h"

/**
 * Set-priority used when writing a console variable.
 *
 * Console variables keep a "who set me last, at what priority" history; a lower priority write is
 * silently ignored while a higher priority value is in effect. These three are the useful ones for a
 * project-side override:
 */
UENUM(BlueprintType)
enum class ECvarSetPriority : uint8
{
	/** Default for game-side settings. Scalability.ini / DeviceProfiles.ini / [ConsoleVariables] still win over it. */
	GameSetting		UMETA(DisplayName = "Game Setting (ini can still win)"),

	/** Enforces the value for the project: beats GameSetting, loses to DeviceProfile / [ConsoleVariables] ini. */
	ProjectSetting	UMETA(DisplayName = "Project Setting"),

	/** Same priority game C++ code uses: beats every ini section. Use when the collection must be final. */
	Code			UMETA(DisplayName = "Code (beats ini)")
};

/**
 * What happens to values this plugin applied earlier, before the new pass runs.
 *
 * Console variables are process-wide and stay where they were last written, so applying preset B
 * after preset A leaves every cvar that only preset A mentions sitting on A's value. ResetFirst
 * clears that up: before writing, every cvar this plugin has ever written is put back to the value
 * it had before the plugin touched it.
 */
UENUM(BlueprintType)
enum class ECvarApplyMode : uint8
{
	/** Plain apply: write the collection, leave everything else alone. */
	ApplyOnly			UMETA(DisplayName = "Apply Only"),

	/**
	 * Revert first, then apply. Puts every cvar previously written by this plugin back to its
	 * pre-plugin value, then writes the collection. Use this when switching between presets, or when
	 * the collection is smaller than the one applied before.
	 */
	ResetFirst			UMETA(DisplayName = "Reset Previous Then Apply")
};

/** One console variable to apply. */
USTRUCT(BlueprintType)
struct FCvarEntry
{
	GENERATED_BODY()

	/** Console variable name, e.g. "r.VolumetricFog". Leading/trailing spaces are ignored. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cvar")
	FString Name;

	/** Value as text, exactly what you would type in the console, e.g. "1" or "0.5". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cvar")
	FString Value;

	/** Uncheck to keep the entry in the collection but skip it when applying. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cvar")
	bool bEnabled = true;

	FCvarEntry() = default;

	FCvarEntry(const FString& InName, const FString& InValue, bool bInEnabled = true)
		: Name(InName)
		, Value(InValue)
		, bEnabled(bInEnabled)
	{
	}
};

/** Result of one apply pass, so a packaged build can be diagnosed from a log line instead of guessing. */
USTRUCT(BlueprintType)
struct FCvarApplyReport
{
	GENERATED_BODY()

	/** Entries that were written successfully. */
	UPROPERTY(BlueprintReadOnly, Category = "Cvar")
	int32 Applied = 0;

	/** Names that do not exist in this build (typo, or an editor-only cvar that got stripped). */
	UPROPERTY(BlueprintReadOnly, Category = "Cvar")
	int32 NotFound = 0;

	/** Entries skipped because bEnabled was false, or because the name was empty. */
	UPROPERTY(BlueprintReadOnly, Category = "Cvar")
	int32 Skipped = 0;

	/**
	 * Entries that were written but did not become the effective value, because something with a
	 * higher set-priority already owns the variable (DeviceProfile, [ConsoleVariables] ini, or an
	 * earlier write at SetByCode). These are also listed in FailedList with the reason.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Cvar")
	int32 Overridden = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Cvar")
	TArray<FString> AppliedList;

	/**
	 * How many cvars were reverted to their pre-plugin value by ECvarApplyMode::ResetFirst (or by
	 * Reset Applied Cvars). Zero when the mode was ApplyOnly.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Cvar")
	int32 Reset = 0;

	/** "name (reason)" pairs. */
	UPROPERTY(BlueprintReadOnly, Category = "Cvar")
	TArray<FString> FailedList;

	bool IsClean() const { return FailedList.Num() == 0; }
};
