
#pragma once

#include "K2Node_ConstructObjectFromClass.h"

#include "K2Node_CreateVisObject.generated.h"

// Base node for custom nodes that create vis system objects
UCLASS( Abstract )
class UK2Node_CreateVisObject : public UK2Node_ConstructObjectFromClass
{
	GENERATED_BODY( )
public:
	// Construct Object From Class API
	void CreatePinsForClass( UClass *InClass, TArray< UEdGraphPin* > *OutClassPins = nullptr ) override;

	// K2Node API
	[[nodiscard]] FText GetMenuCategory( ) const override;

	// EdGraphNode API
	[[nodiscard]] FSlateIcon GetIconAndTint( FLinearColor &OutColor ) const override;
	[[nodiscard]] bool CanJumpToDefinition( ) const override;
	void JumpToDefinition( ) const override;
	[[nodiscard]] FString GetPinMetaData( FName InPinName, FName InKey ) override;

	// Construct Object From Class API
protected:
	[[nodiscard]] FText GetDefaultNodeTitle( ) const override;

	// Determine if there are any configuration problems with this node instance
	[[nodiscard]] virtual bool CheckForErrors( const FKismetCompilerContext &CompilerContext ) const;
};