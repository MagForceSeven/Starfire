
#pragma once

#include "K2Node_CreateVisObject.h"

#include "K2Node_CreateVisToggle.generated.h"

// Custom node for creating new VisToggle instances mid-Visualization
UCLASS( )
class STARFIREACTIONVISDEVELOPER_API UK2Node_CreateVisToggle : public UK2Node_CreateVisObject
{
	GENERATED_BODY( )
public:
	UK2Node_CreateVisToggle( );

	// EdGraph Node API
	[[nodiscard]] bool IsCompatibleWithGraph( const UEdGraph *TargetGraph ) const override;
	void ExpandNode( FKismetCompilerContext &CompilerContext, UEdGraph *SourceGraph ) override;

	// Construct Object From Class API
protected:
	[[nodiscard]] FText GetBaseNodeTitle( ) const override;
	[[nodiscard]] FText GetNodeTitleFormat( ) const override;
	[[nodiscard]] UClass* GetClassPinBaseClass( ) const override;

	// Create Vis Object API
	[[nodiscard]] bool CheckForErrors( const FKismetCompilerContext &CompilerContext ) const override;
};