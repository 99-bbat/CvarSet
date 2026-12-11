// Copyright (c) 2026. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "CvarSetTypes.h"

#include "CvarCollectionAsset.generated.h"

/**
 * A cookable, self-contained list of console variables.
 *
 * Why not use the Console Variables Editor collection asset directly: that asset's class lives in the
 * ConsoleVariablesEditorRuntime module, which only ships editor binaries, so it does not exist inside a
 * packaged build. This asset keeps the data as plain strings belonging to this module, which is cooked
 * and staged as a normal runtime module.
 *
 * In the editor, point "Source Collection Asset" at a Console Variables Editor collection and press
 * "Import From Source Collection Asset" to copy the entries over.
 */
UCLASS(BlueprintType, meta = (DisplayName = "Cvar Collection"))
class CVARSET_API UCvarCollectionAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Optional note for whoever opens this asset later. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cvar Collection")
	FText Description;

	/** The console variables to apply. Order does not matter. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cvar Collection", meta = (TitleProperty = "Name"))
	TArray<FCvarEntry> Entries;

	UFUNCTION(BlueprintPure, Category = "Cvar Collection", meta = (DisplayName = "Num"))
	int32 Num() const { return Entries.Num(); }

	/** Direct access for C++ callers; no copy. */
	const TArray<FCvarEntry>& GetEntries() const { return Entries; }

	/** Returns false when the name is not present. */
	UFUNCTION(BlueprintCallable, Category = "Cvar Collection", meta = (DisplayName = "Find Value"))
	bool FindValue(const FString& InName, FString& OutValue, bool& bOutEnabled) const;

	/** Adds the entry, or updates the existing entry with the same name (case-insensitive). */
	UFUNCTION(BlueprintCallable, Category = "Cvar Collection", meta = (DisplayName = "Add Or Replace"))
	void AddOrReplace(const FString& InName, const FString& InValue, bool bInEnabled = true);

	UFUNCTION(BlueprintCallable, Category = "Cvar Collection", meta = (DisplayName = "Sort By Name"))
	void SortEntriesByName();

#if WITH_EDITORONLY_DATA
	/**
	 * Optional: a Console Variables Editor collection asset ("ConsoleVariablesAsset") to copy from.
	 * This is an untyped object reference on purpose, so this plugin never has to link against the
	 * editor-only module that declares that class.
	 */
	UPROPERTY(EditAnywhere, Category = "Import", meta = (DisplayName = "Source Collection Asset"))
	TObjectPtr<UObject> SourceCollectionAsset;

	/** When true the import clears this asset first, otherwise it merges into what is already here. */
	UPROPERTY(EditAnywhere, Category = "Import", meta = (DisplayName = "Replace Existing Entries"))
	bool bReplaceExistingOnImport = true;
#endif

#if WITH_EDITOR
	/** Copies every entry out of SourceCollectionAsset using reflection. Safe to press twice. */
	UFUNCTION(CallInEditor, Category = "Import", meta = (DisplayName = "Import From Source Collection Asset"))
	void ImportFromSourceCollectionAsset();
#endif
};
