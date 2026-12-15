#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

/** Editor-only tools (M6): seed browser, biome/slope debug views, one-click regenerate. */
class FWorldGenEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
