
#pragma once

#include "../Private/ActionVisBase.h"

#include "VisTask.generated.h"

// Base class for async utilities run by Visualizations
UCLASS( Abstract, Blueprintable )
class STARFIREACTIONVIS_API UVisTask : public UActionVisBase
{
	GENERATED_BODY( )
public:
};