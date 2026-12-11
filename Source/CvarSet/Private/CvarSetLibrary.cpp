// Copyright (c) 2026. All Rights Reserved.

#include "CvarSetLibrary.h"

#include "CvarCollectionAsset.h"
#include "CvarSetModule.h"

#include "HAL/IConsoleManager.h"

namespace CvarSetPrivate
{
	static EConsoleVariableFlags ToSetBy(ECvarSetPriority Priority)
	{
		switch (Priority)
		{
		case ECvarSetPriority::ProjectSetting:
			return ECVF_SetByProjectSetting;
		case ECvarSetPriority::Code:
			return ECVF_SetByCode;
		case ECvarSetPriority::GameSetting:
		default:
			return ECVF_SetByGameSetting;
		}
	}

	/**
	 * The value each cvar had before this plugin first wrote it.
	 *
	 * Console variables expose no "engine default" that C++ can restore on demand (IConsoleVariable::Unset
	 * only does something when the cvar history feature is compiled in, which it is not here), so the only
	 * reliable way to undo our own writes is to remember what was there beforehand. Keyed by cvar name and
	 * kept process-wide, because cvars themselves are process-wide.
	 */
	static TMap<FName, FString>& GetBaselineMap()
	{
		static TMap<FName, FString> Baselines;
		return Baselines;
	}

	/** Remembers the current value of Variable the first time we are about to write it. */
	static void RecordBaselineIfNeeded(FName Name, IConsoleVariable* Variable)
	{
		if (!Variable)
		{
			return;
		}

		TMap<FName, FString>& Baselines = GetBaselineMap();
		if (!Baselines.Contains(Name))
		{
			Baselines.Add(Name, Variable->GetString());
		}
	}

	/**
	 * Puts every recorded cvar back to its pre-plugin value and returns how many actually landed on it.
	 * SetBy should match the priority used by the writes being undone, otherwise a higher priority write
	 * wins and the value stays put.
	 */
	static int32 ResetAllRecorded(EConsoleVariableFlags SetBy)
	{
		int32 Restored = 0;

		for (const TPair<FName, FString>& Pair : GetBaselineMap())
		{
			IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Pair.Key.ToString(), /*bTrackAndLogChanges*/ false);
			if (!Variable || !Variable->IsEnabled())
			{
				continue;
			}

			Variable->Set(*Pair.Value, SetBy);

			if (Variable->GetString().Equals(Pair.Value, ESearchCase::IgnoreCase))
			{
				++Restored;
			}
			else
			{
				UE_LOG(LogCvarSet, Warning,
					TEXT("Reset '%s': wanted back '%s' but the effective value is '%s' (a higher set-priority source owns it)."),
					*Pair.Key.ToString(), *Pair.Value, *Variable->GetString());
			}
		}

		return Restored;
	}

	/** Returns false and fills OutReason when the variable could not be written. */
	static bool ApplySingle(const FString& InName, const FString& InValue, EConsoleVariableFlags SetBy, FString& OutReason, bool& bOutOverridden)
	{
		bOutOverridden = false;

		const FString Name = InName.TrimStartAndEnd();
		if (Name.IsEmpty())
		{
			OutReason = TEXT("empty name");
			return false;
		}

		IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Name, /*bTrackAndLogChanges*/ false);
		if (!Variable)
		{
			OutReason = TEXT("not found in this build");
			return false;
		}

		if (!Variable->IsEnabled())
		{
			OutReason = TEXT("console object is disabled");
			return false;
		}

		const FString Value = InValue.TrimStartAndEnd();

		// Remember what was here before the plugin ever touched this cvar, so ResetFirst can put it back.
		RecordBaselineIfNeeded(FName(*Name), Variable);

		// ECVF_ReadOnly only blocks console input; C++ is still allowed to write, so it is not treated as a failure.
		Variable->Set(*Value, SetBy);

		// A write at a priority that is not higher than the one currently in effect is silently
		// ignored by the console manager, so read back and say something instead of pretending it worked.
		const FString Current = Variable->GetString();
		if (!Current.Equals(Value, ESearchCase::IgnoreCase))
		{
			bOutOverridden = true;
			OutReason = FString::Printf(
				TEXT("written but overridden, effective value is '%s'; a higher set-priority source owns it (DeviceProfile / [ConsoleVariables] ini / an earlier Code write)"),
				*Current);

			UE_LOG(LogCvarSet, Warning, TEXT("Cvar '%s': %s"), *Name, *OutReason);
			return true;
		}

		return true;
	}
}

FCvarApplyReport UCvarSetLibrary::ApplyCvarCollection(UCvarCollectionAsset* Collection, ECvarSetPriority Priority, ECvarApplyMode Mode)
{
	if (!Collection)
	{
		UE_LOG(LogCvarSet, Warning, TEXT("ApplyCvarCollection: no collection asset given."));
		return FCvarApplyReport();
	}

	FCvarApplyReport Report = ApplyCvarEntries(Collection->GetEntries(), Priority, Mode);

	UE_LOG(LogCvarSet, Log,
		TEXT("Applied cvar collection '%s': %d applied (%d overridden), %d not found, %d skipped, %d reset first."),
		*Collection->GetName(), Report.Applied, Report.Overridden, Report.NotFound, Report.Skipped, Report.Reset);

	for (const FString& Failure : Report.FailedList)
	{
		UE_LOG(LogCvarSet, Warning, TEXT("  failed: %s"), *Failure);
	}

	return Report;
}

FCvarApplyReport UCvarSetLibrary::ApplyCvarEntries(const TArray<FCvarEntry>& Entries, ECvarSetPriority Priority, ECvarApplyMode Mode)
{
	FCvarApplyReport Report;
	const EConsoleVariableFlags SetBy = CvarSetPrivate::ToSetBy(Priority);

	// Undo everything this plugin wrote before touching the new values, so a cvar that only existed
	// in the previous collection does not stay stuck on its old value.
	if (Mode == ECvarApplyMode::ResetFirst)
	{
		Report.Reset = CvarSetPrivate::ResetAllRecorded(SetBy);
		UE_LOG(LogCvarSet, Log,
			TEXT("Reset First: put %d previously written cvar(s) back to their pre-plugin values."),
			Report.Reset);
	}

	for (const FCvarEntry& Entry : Entries)
	{
		if (!Entry.bEnabled)
		{
			++Report.Skipped;
			continue;
		}

		FString Reason;
		bool bOverridden = false;
		if (CvarSetPrivate::ApplySingle(Entry.Name, Entry.Value, SetBy, Reason, bOverridden))
		{
			++Report.Applied;
			Report.AppliedList.Add(Entry.Name.TrimStartAndEnd());

			if (bOverridden)
			{
				++Report.Overridden;
				Report.FailedList.Add(FString::Printf(TEXT("%s (%s)"), *Entry.Name, *Reason));
			}
		}
		else
		{
			if (Reason.Equals(TEXT("not found in this build"), ESearchCase::CaseSensitive))
			{
				++Report.NotFound;
			}
			Report.FailedList.Add(FString::Printf(TEXT("%s (%s)"), *Entry.Name, *Reason));
		}
	}

	return Report;
}

bool UCvarSetLibrary::SetCvar(const FString& Name, const FString& Value, ECvarSetPriority Priority)
{
	FString Reason;
	bool bOverridden = false;
	const bool bApplied = CvarSetPrivate::ApplySingle(Name, Value, CvarSetPrivate::ToSetBy(Priority), Reason, bOverridden);
	if (!bApplied)
	{
		UE_LOG(LogCvarSet, Warning, TEXT("SetCvar('%s'): %s"), *Name, *Reason);
	}
	return bApplied && !bOverridden;
}

FString UCvarSetLibrary::GetCvar(const FString& Name)
{
	const IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Name.TrimStartAndEnd(), /*bTrackAndLogChanges*/ false);
	return Variable ? Variable->GetString() : FString();
}

bool UCvarSetLibrary::DoesCvarExist(const FString& Name)
{
	return IConsoleManager::Get().FindConsoleVariable(*Name.TrimStartAndEnd(), /*bTrackAndLogChanges*/ false) != nullptr;
}

int32 UCvarSetLibrary::ResetAppliedCvars(ECvarSetPriority Priority)
{
	// Same set-priority as the writes being undone. Using ECVF_SetByCode here would "work" but would
	// also raise the cvar's priority, after which a normal ProjectSetting apply is silently ignored -
	// a trap that is very hard to see from the outside.
	const int32 Restored = CvarSetPrivate::ResetAllRecorded(CvarSetPrivate::ToSetBy(Priority));

	UE_LOG(LogCvarSet, Log,
		TEXT("Reset Applied Cvars: %d of %d tracked cvar(s) went back to their pre-plugin values."),
		Restored, CvarSetPrivate::GetBaselineMap().Num());

	return Restored;
}

int32 UCvarSetLibrary::GetAppliedCvarCount()
{
	return CvarSetPrivate::GetBaselineMap().Num();
}
