
#pragma once

#include "Modules/ModuleInterface.h"

// UE module definition for Editor only functionality for the StarfireActionVis plugin
class FStarfireActionVisEditor : public IModuleInterface
{
public:
	// Module Interface API
	void StartupModule( ) override;
	void ShutdownModule( ) override;
};