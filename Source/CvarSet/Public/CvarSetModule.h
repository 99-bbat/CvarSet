// Copyright (c) 2026. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

CVARSET_API DECLARE_LOG_CATEGORY_EXTERN(LogCvarSet, Log, All);

class FCvarSetModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
