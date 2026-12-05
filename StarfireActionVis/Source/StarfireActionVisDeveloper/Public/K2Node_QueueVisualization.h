
#pragma once

#include "K2Node_CreateLatentVisObject.h"

#include "K2Node_QueueVisualization.generated.h"

// Custom node for creating & queuing a new visualization for displaying side effects
UCLASS( )
class STARFIREACTIONVISDEVELOPER_API UK2Node_QueueVisualization : public UK2Node_CreateLatentVisObject
{
	GENERATED_BODY( )
public:
	UK2Node_QueueVisualization( );

	// EdGraph Node API
	void AllocateDefaultPins( ) override;
	[[nodiscard]] bool IsCompatibleWithGraph( const UEdGraph *TargetGraph ) const override;
	
	// Construct Object From Class API
protected:
	[[nodiscard]] FText GetBaseNodeTitle( ) const override;
	[[nodiscard]] FText GetNodeTitleFormat( ) const override;
	[[nodiscard]] UClass* GetClassPinBaseClass( ) const override;
};