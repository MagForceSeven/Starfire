
#pragma once

#include "Modules/ModuleInterface.h"

// UE module definition for runtime implementation of StarfireActionVis plugin
class FStarfireActionVis : public IModuleInterface
{
public:
	// Module Interface API
	void StartupModule( ) override;
	void ShutdownModule( ) override;
};

DECLARE_LOG_CATEGORY_EXTERN( LogStarfireActionVis, Log, Log );