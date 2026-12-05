
#pragma once

#include "Modules/ModuleInterface.h"

// UE module definition for Uncooked Only build functionality for the StarfireActionVis plugin
class FStarfireActionVisDeveloper : public IModuleInterface
{
public:
	// Module Interface API
	void StartupModule( ) override;
	void ShutdownModule( ) override;
};