// Copyright (c) 2026. All Rights Reserved.

#include "CvarCollectionAsset.h"

#include "CvarSetModule.h"

#include "UObject/UnrealType.h"
#include "UObject/StrProperty.h"

namespace CvarSetPrivate
{
	/**
	 * The Console Variables Editor stores a per-entry checkbox as ECheckBoxState (a namespaced enum with
	 * an int32 underlying type), so the reflection path has to go through an FEnumProperty. Anything
	 * unknown is treated as "enabled" rather than dropping the entry.
	 */
	static bool ReadEntryEnabledFromCollection(const void* ElementPtr, const UScriptStruct* Struct)
	{
		if (!ElementPtr || !Struct)
		{
			return true;
		}

		const FProperty* StateProperty = FindFProperty<FProperty>(Struct, TEXT("CheckedState"));
		if (!StateProperty)
		{
			return true;
		}

		// GetSignedIntPropertyValue expects the address OF the property value, not the container,
		// so resolve the offset first.
		const void* StateAddress = StateProperty->ContainerPtrToValuePtr<void>(ElementPtr);

		int64 RawValue = 1;
		if (const FEnumProperty* EnumProperty = CastField<FEnumProperty>(StateProperty))
		{
			if (const FNumericProperty* UnderlyingProperty = CastField<FNumericProperty>(EnumProperty->GetUnderlyingProperty()))
			{
				RawValue = UnderlyingProperty->GetSignedIntPropertyValue(StateAddress);
			}
		}
		else if (const FNumericProperty* NumericProperty = CastField<FNumericProperty>(StateProperty))
		{
			RawValue = NumericProperty->GetSignedIntPropertyValue(StateAddress);
		}

		// ECheckBoxState: 0 = Unchecked, 1 = Checked, 2 = Undetermined (treated as enabled).
		return RawValue != 0;
	}
}

bool UCvarCollectionAsset::FindValue(const FString& InName, FString& OutValue, bool& bOutEnabled) const
{
	const FString Trimmed = InName.TrimStartAndEnd();

	for (const FCvarEntry& Entry : Entries)
	{
		if (Entry.Name.Equals(Trimmed, ESearchCase::IgnoreCase))
		{
			OutValue = Entry.Value;
			bOutEnabled = Entry.bEnabled;
			return true;
		}
	}

	return false;
}

void UCvarCollectionAsset::AddOrReplace(const FString& InName, const FString& InValue, bool bInEnabled)
{
	const FString Trimmed = InName.TrimStartAndEnd();

	for (FCvarEntry& Entry : Entries)
	{
		if (Entry.Name.Equals(Trimmed, ESearchCase::IgnoreCase))
		{
			Entry.Value = InValue.TrimStartAndEnd();
			Entry.bEnabled = bInEnabled;
			return;
		}
	}

	FCvarEntry NewEntry;
	NewEntry.Name = Trimmed;
	NewEntry.Value = InValue.TrimStartAndEnd();
	NewEntry.bEnabled = bInEnabled;
	Entries.Add(NewEntry);
}

void UCvarCollectionAsset::SortEntriesByName()
{
	Entries.Sort([](const FCvarEntry& A, const FCvarEntry& B)
	{
		return A.Name < B.Name;
	});
}

#if WITH_EDITOR
void UCvarCollectionAsset::ImportFromSourceCollectionAsset()
{
	UObject* Source = SourceCollectionAsset;
	if (!Source)
	{
		UE_LOG(LogCvarSet, Warning,
			TEXT("[%s] Import: assign a console variable collection asset to 'Source Collection Asset' first."),
			*GetName());
		return;
	}

	// The Console Variables Editor serializes its data as:
	//   TArray<FConsoleVariablesEditorAssetSaveData> SavedCommands;
	//     FString CommandName; FString CommandValueAsString; ECheckBoxState CheckedState;
	// We read it by name so this plugin never has to link against the editor-only module.
	FArrayProperty* ArrayProperty = FindFProperty<FArrayProperty>(Source->GetClass(), TEXT("SavedCommands"));
	FStructProperty* StructProperty = ArrayProperty ? CastField<FStructProperty>(ArrayProperty->Inner) : nullptr;
	if (!ArrayProperty || !StructProperty)
	{
		UE_LOG(LogCvarSet, Error,
			TEXT("[%s] Import: '%s' has no 'SavedCommands' array, so it is not a console variable collection asset."),
			*GetName(), *Source->GetName());
		return;
	}

	FStrProperty* NameProperty = FindFProperty<FStrProperty>(StructProperty->Struct, TEXT("CommandName"));
	FStrProperty* ValueProperty = FindFProperty<FStrProperty>(StructProperty->Struct, TEXT("CommandValueAsString"));
	if (!NameProperty || !ValueProperty)
	{
		UE_LOG(LogCvarSet, Error,
			TEXT("[%s] Import: '%s' uses an unexpected entry layout (CommandName / CommandValueAsString not found)."),
			*GetName(), *Source->GetName());
		return;
	}

	FScriptArrayHelper Helper(ArrayProperty, ArrayProperty->ContainerPtrToValuePtr<void>(Source));

	Modify();

	if (bReplaceExistingOnImport)
	{
		Entries.Reset();
	}

	int32 ImportedCount = 0;
	int32 DisabledCount = 0;

	for (int32 Index = 0; Index < Helper.Num(); ++Index)
	{
		const void* ElementPtr = Helper.GetRawPtr(Index);

		// ContainerPtrToValuePtr applies the property's offset inside the struct. Using
		// GetPropertyValuePtr here would reinterpret the struct base address as an FString and
		// silently hand back whatever member happens to sit at offset 0 (CommandName).
		const FString EntryName = NameProperty->ContainerPtrToValuePtr<FString>(ElementPtr)->TrimStartAndEnd();
		const FString EntryValue = ValueProperty->ContainerPtrToValuePtr<FString>(ElementPtr)->TrimStartAndEnd();
		const bool bEnabled = CvarSetPrivate::ReadEntryEnabledFromCollection(ElementPtr, StructProperty->Struct);

		if (EntryName.IsEmpty())
		{
			continue;
		}

		AddOrReplace(EntryName, EntryValue, bEnabled);
		++ImportedCount;
		if (!bEnabled)
		{
			++DisabledCount;
		}
	}

	SortEntriesByName();
	MarkPackageDirty();

	// Refresh the details panel so the new entries show up immediately.
	if (FProperty* EntriesProperty = FindFProperty<FProperty>(GetClass(), GET_MEMBER_NAME_CHECKED(UCvarCollectionAsset, Entries)))
	{
		FPropertyChangedEvent ChangedEvent(EntriesProperty);
		PostEditChangeProperty(ChangedEvent);
	}

	UE_LOG(LogCvarSet, Log,
		TEXT("[%s] Import: %d entry/entries copied from '%s' (%d of them unchecked in the source)."),
		*GetName(), ImportedCount, *Source->GetName(), DisabledCount);
}
#endif // WITH_EDITOR
