
#pragma once

#include "K2Node_CreateVisObject.h"

#include "K2Node_CreateLatentVisObject.generated.h"

// Base node for the creating visualization objects that produce latent effects
UCLASS( Abstract )
class UK2Node_CreateLatentVisObject : public UK2Node_CreateVisObject
{
	GENERATED_BODY( )
public:
	// Pin Accessors
	[[nodiscard]] UEdGraphPin* GetFinishPin( ) const;
	[[nodiscard]] UEdGraphPin* GetFinishVisPin( ) const;
	[[nodiscard]] UEdGraphPin* GetSettlePin( ) const;
	[[nodiscard]] UEdGraphPin* GetSettleVisPin( ) const;
	[[nodiscard]] UEdGraphPin* GetFinishWithErrorPin( ) const;
	[[nodiscard]] UEdGraphPin* GetErrorMessagePin( ) const;

	// Construct Object From Class API
	[[nodiscard]] bool IsSpawnVarPin( UEdGraphPin *Pin ) const override;
	void CreatePinsForClass( UClass *InClass, TArray< UEdGraphPin* > *OutClassPins ) override;

	// K2Node API
	[[nodiscard]] FName GetCornerIcon( ) const override;
	[[nodiscard]] bool IsLatentForMacros( ) const override { return true; }

	// EdGraph Node API
	void AllocateDefaultPins( ) override;
	void ExpandNode( FKismetCompilerContext &CompilerContext, UEdGraph *SourceGraph ) override;

protected:
	// Configuration hooks for derived types to specify factory and start functions
	FName Create_FunctionName;
	FName Start_FunctionName;
	FName Start_ParamName;

	// Create Vis Object API
	[[nodiscard]] bool CheckForErrors( const FKismetCompilerContext &CompilerContext ) const override;
	
private:
	// Pin Names
	static const FName FinishPinName;
	static const FName FinishVisPinName;
	static const FName SettlePinName;
	static const FName SettleVisPinName;
	static const FName FinishWithErrorPinName;
	static const FName ErrorMessagePinName;

	// Expected parameter names for the factory function
	static const FName VisType_ParamName;
	static const FName Settle_ParamName;
	static const FName Finish_ParamName;
	static const FName FinishError_ParamName;
};