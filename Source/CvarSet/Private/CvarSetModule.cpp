// Copyright (c) 2026. All Rights Reserved.

#include "CvarSetModule.h"

DEFINE_LOG_CATEGORY(LogCvarSet);

void FCvarSetModule::StartupModule()
{
	UE_LOG(LogCvarSet, Log, TEXT("CvarSet module started."));
}

void FCvarSetModule::ShutdownModule()
{
	UE_LOG(LogCvarSet, Log, TEXT("CvarSet module shut down."));
}

IMPLEMENT_MODULE(FCvarSetModule, CvarSet)
