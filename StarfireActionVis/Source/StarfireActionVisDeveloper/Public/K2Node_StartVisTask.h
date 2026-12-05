
#pragma once

#include "K2Node_CreateLatentVisObject.h"

#include "K2Node_StartVisTask.generated.h"

// Custom node for creating new sub-task in the middle of a visualization or task
UCLASS( )
class STARFIREACTIONVISDEVELOPER_API UK2Node_StartVisTask : public UK2Node_CreateLatentVisObject
{
	GENERATED_BODY( )
public:
	UK2Node_StartVisTask( );

	// EdGraph Node API
	void AllocateDefaultPins( ) override;
	[[nodiscard]] bool IsCompatibleWithGraph( const UEdGraph *TargetGraph ) const override;
	
	// Construct Object From Class API
protected:
	[[nodiscard]] FText GetBaseNodeTitle( ) const override;
	[[nodiscard]] FText GetNodeTitleFormat( ) const override;
	[[nodiscard]] UClass* GetClassPinBaseClass( ) const override;
};