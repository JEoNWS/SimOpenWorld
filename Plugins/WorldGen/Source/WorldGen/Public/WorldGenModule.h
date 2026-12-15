#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

WORLDGEN_API DECLARE_LOG_CATEGORY_EXTERN(LogWorldGen, Log, All);

class FWorldGenModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
