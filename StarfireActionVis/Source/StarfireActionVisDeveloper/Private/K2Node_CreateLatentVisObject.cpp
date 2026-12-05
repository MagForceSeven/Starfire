
#include "K2Node_CreateLatentVisObject.h"

#include "ActionVisBase.h"
#include "ActionVisKismetLibrary.h"

// Starfire Utilities
#include "StarfireK2Utilities.h"

// Blueprint Graph
#include "K2Node_CallFunction.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_DynamicCast.h"

// Kismet Compiler
#include "KismetCompiler.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(K2Node_CreateLatentVisObject)

#define LOCTEXT_NAMESPACE "K2Node_CreateLatentVisObject"

const FName UK2Node_CreateLatentVisObject::FinishPinName( TEXT( "Finish" ) );
const FName UK2Node_CreateLatentVisObject::FinishVisPinName( TEXT( "FinishVis" ) );
const FName UK2Node_CreateLatentVisObject::SettlePinName( TEXT( "Settle" ) );
const FName UK2Node_CreateLatentVisObject::SettleVisPinName( TEXT( "SettleVis" ) );
const FName UK2Node_CreateLatentVisObject::FinishWithErrorPinName( TEXT( "FinishWithError" ) );
const FName UK2Node_CreateLatentVisObject::ErrorMessagePinName( TEXT( "ErrorMessage" ) );

const FName UK2Node_CreateLatentVisObject::VisType_ParamName( TEXT( "VisType" ) );
const FName UK2Node_CreateLatentVisObject::Settle_ParamName( TEXT( "OnSettle" ) );
const FName UK2Node_CreateLatentVisObject::Finish_ParamName( TEXT( "OnFinished" ) );
const FName UK2Node_CreateLatentVisObject::FinishError_ParamName( TEXT( "OnError" ) );

void UK2Node_CreateLatentVisObject::AllocateDefaultPins( )
{
	Super::AllocateDefaultPins( );

	const auto ResultPin = GetResultPin( );

	const auto SettlePin = CreatePin( EGPD_Output, UEdGraphSchema_K2::PC_Exec, SettlePinName );
	SettlePin->PinFriendlyName = LOCTEXT( "SettlePin_FriendlyName", "Settling" );
	SetPinToolTip( *SettlePin, LOCTEXT( "SettlePin_Tooltip", "The Visualization has begun settling" ) );

	const auto SettleVisPin = CreatePin( EGPD_Output, ResultPin->PinType, SettleVisPinName );
	SettleVisPin->PinFriendlyName = LOCTEXT( "SettleVisPin_FriendlyName", "Settling - Vis" );
	SetPinToolTip( *SettleVisPin, LOCTEXT( "SettleVisPin_Tooltip", "The Visualization that has begun settling" ) );
	SettleVisPin->bAdvancedView = true;

	const auto FinishPin = CreatePin( EGPD_Output, UEdGraphSchema_K2::PC_Exec, FinishPinName );
	FinishPin->PinFriendlyName = LOCTEXT( "FinishPin_FriendlyName", "Finished" );
	SetPinToolTip( *FinishPin, LOCTEXT( "FinishPin_Tooltip", "The Visualization has completed" ) );

	const auto FinishVisPin = CreatePin( EGPD_Output, ResultPin->PinType, FinishVisPinName );
	FinishVisPin->PinFriendlyName = LOCTEXT( "FinishVisPin_FriendlyName", "Finished - Vis" );
	SetPinToolTip( *FinishVisPin, LOCTEXT( "FinishVisPin_Tooltip", "The Visualization that has completed" ) );
	FinishVisPin->bAdvancedView = true;

	const auto ErrorFinishPin = CreatePin( EGPD_Output, UEdGraphSchema_K2::PC_Exec, FinishWithErrorPinName );
	ErrorFinishPin->bAdvancedView = true;
	ErrorFinishPin->PinFriendlyName = LOCTEXT( "ErrorFinishPin_FriendlyName", "Finished with Error" );
	SetPinToolTip( *ErrorFinishPin, LOCTEXT( "ErrorFinishPin_Tooltip", "The Visualization finished but with some sort of error" ) );

	const auto ErrorMessagePin = CreatePin( EGPD_Output, UEdGraphSchema_K2::PC_String, ErrorMessagePinName );
	ErrorMessagePin->bAdvancedView = true;
	ErrorMessagePin->PinFriendlyName = LOCTEXT( "ErrorMessagePin_FriendlyName", "Error Message" );
	SetPinToolTip( *ErrorMessagePin, LOCTEXT( "ErrorMessagePin_Tooltip", "The message indicating what error occurred while running the Visualization" ) );

	if (AdvancedPinDisplay == ENodeAdvancedPins::NoPins)
		AdvancedPinDisplay = ENodeAdvancedPins::Hidden;
}

void UK2Node_CreateLatentVisObject::ExpandNode( FKismetCompilerContext &CompilerContext, UEdGraph *SourceGraph )
{
	Super::ExpandNode( CompilerContext, SourceGraph );

	if (CheckForErrors( CompilerContext ))
	{
		BreakAllNodeLinks( );

		return;
	}

	const auto Schema = Cast< UEdGraphSchema_K2 >( GetSchema( ) );

	///////////////////////////////////////////////////////////////////////////////////
	// Cache off versions of all our important pins
	const auto Create_ClassPin = GetClassPin( );
	const auto ClassToSpawn = GetClassToSpawn( );

	const auto Create_Exec = GetExecPin( );
	const auto Create_Then = GetThenPin( );
	const auto Create_Result = GetResultPin( );

	const auto Create_Settle = GetSettlePin( );
	const auto Create_SettleVis = GetSettleVisPin( );
	const auto Create_Finish = GetFinishPin( );
	const auto Create_FinishVis = GetFinishVisPin( );
	const auto Create_FinishError = GetFinishWithErrorPin( );
	const auto Create_FinishErrorMsg = GetErrorMessagePin( );

	///////////////////////////////////////////////////////////////////////////////////
	// Call a function to create an instance of a vis object
	const auto CallCreate = CompilerContext.SpawnIntermediateNode< UK2Node_CallFunction >( this, SourceGraph );
	CallCreate->FunctionReference.SetExternalMember( Create_FunctionName, UActionVisKismetLibrary::StaticClass( ) );
	CallCreate->AllocateDefaultPins( );

	const auto CallCreate_Exec = CallCreate->GetExecPin( );
	const auto CallCreate_Result = CallCreate->GetReturnValuePin( );

	const auto CallCreate_VisType = CallCreate->FindPinChecked( VisType_ParamName );
	const auto CallCreate_Settle = CallCreate->FindPinChecked( Settle_ParamName );
	const auto CallCreate_Finish = CallCreate->FindPinChecked( Finish_ParamName );
	const auto CallCreate_Error = CallCreate->FindPinChecked( FinishError_ParamName );

	CompilerContext.MovePinLinksToIntermediate( *Create_Exec, *CallCreate_Exec );

	CompilerContext.MovePinLinksToIntermediate( *Create_ClassPin, *CallCreate_VisType );

	CallCreate_Result->PinType = Create_Result->PinType;
	CompilerContext.MovePinLinksToIntermediate( *Create_Result, *CallCreate_Result );

	///////////////////////////////////////////////////////////////////////////////////
	// Call a function to start the execution of the vis object
	const auto CallStart = CompilerContext.SpawnIntermediateNode< UK2Node_CallFunction >( this, SourceGraph );
	CallStart->FunctionReference.SetExternalMember( Start_FunctionName, UActionVisKismetLibrary::StaticClass( ) );
	CallStart->AllocateDefaultPins( );

	const auto CallStart_Exec = CallStart->GetExecPin( );
	const auto CallStart_Then = CallStart->GetThenPin( );

	const auto CallStart_Vis = CallStart->FindPinChecked( Start_ParamName );

	CallCreate_Result->MakeLinkTo( CallStart_Vis );
	CompilerContext.MovePinLinksToIntermediate( *Create_Then, *CallStart_Then );

	///////////////////////////////////////////////////////////////////////////////////
	// Types needed for creating the custom event nodes that will get bound to the delegates
	static const FEdGraphPinType VisPinType( UEdGraphSchema_K2::PC_Object, NAME_None, UActionVisBase::StaticClass( ), EPinContainerType::None, false, FEdGraphTerminalType( ) );
	static const FName VisPinName( "Vis" );
	
	///////////////////////////////////////////////////////////////////////////////////
	// On Settle Delegate
	if (!Create_Settle->LinkedTo.IsEmpty( ))
	{
		const auto SettleEvent = StarfireK2Utilities::CreateCustomEvent( CompilerContext, CallCreate_Settle, SourceGraph, this, Create_Settle );
		const auto SettleVisPin = SettleEvent->CreateUserDefinedPin( VisPinName, VisPinType, EGPD_Output );

		const auto SettleCast = CompilerContext.SpawnIntermediateNode< UK2Node_DynamicCast >( this, SourceGraph );
		SettleCast->TargetType = CastChecked< UClass >( Create_Result->PinType.PinSubCategoryObject );
		SettleCast->SetPurity( true );
		SettleCast->AllocateDefaultPins( );

		const auto SettleCast_Input = SettleCast->GetCastSourcePin( );
		const auto SettleCast_Output = SettleCast->GetCastResultPin( );

		Schema->TryCreateConnection( SettleVisPin, SettleCast_Input );
		CompilerContext.MovePinLinksToIntermediate( *Create_SettleVis, *SettleCast_Output );
	}

	///////////////////////////////////////////////////////////////////////////////////
	// On Finished Delegate
	if (!Create_Finish->LinkedTo.IsEmpty( ))
	{
		const auto FinishEvent = StarfireK2Utilities::CreateCustomEvent( CompilerContext, CallCreate_Finish, SourceGraph, this, Create_Finish );
		const auto FinishVisPin = FinishEvent->CreateUserDefinedPin( VisPinName, VisPinType, EGPD_Output );

		const auto FinishCast = CompilerContext.SpawnIntermediateNode< UK2Node_DynamicCast >( this, SourceGraph );
		FinishCast->TargetType = CastChecked< UClass >( Create_Result->PinType.PinSubCategoryObject );
		FinishCast->SetPurity( true );
		FinishCast->AllocateDefaultPins( );

		const auto FinishCast_Input = FinishCast->GetCastSourcePin( );
		const auto FinishCast_Output = FinishCast->GetCastResultPin( );

		Schema->TryCreateConnection( FinishVisPin, FinishCast_Input );
		CompilerContext.MovePinLinksToIntermediate( *Create_FinishVis, *FinishCast_Output );
	}

	///////////////////////////////////////////////////////////////////////////////////
	// Error Delegate
	if (!Create_FinishError->LinkedTo.IsEmpty( ))
	{
		const auto ErrorEvent = StarfireK2Utilities::CreateCustomEvent( CompilerContext, CallCreate_Error, SourceGraph, this, Create_FinishError );
		const auto ErrorEvent_MessagePin = ErrorEvent->CreateUserDefinedPin( ErrorMessagePinName, Create_FinishErrorMsg->PinType, EGPD_Output );
		CompilerContext.MovePinLinksToIntermediate( *Create_FinishErrorMsg, *ErrorEvent_MessagePin );
	}

	//////////////////////////////////////////////////////////////////////////
	// Create the nodes for assigning to all the 'ExposeOnSpawn' members of the vis object
	const auto SpawnSetters_LastThen = FKismetCompilerUtilities::GenerateAssignmentNodes( CompilerContext, SourceGraph, CallCreate, this, CallCreate_Result, ClassToSpawn );

	///////////////////////////////////////////////////////////////////////////////////
	// Create the nodes and wire up the custom EventDispatchers to the end of the member assignments
	auto IsGenerated = [ this ]( UEdGraphPin *Pin ) -> bool { return this->IsSpawnVarPin( Pin ); };
	const auto EventDispatcher_LastThen = StarfireK2Utilities::ExpandDispatcherPins( CompilerContext, SourceGraph, this, SpawnSetters_LastThen, ClassToSpawn, CallCreate_Result, IsGenerated );

	//////////////////////////////////////////////////////////////////////////
	// Append the call to the start function to the end of the dispatch assignments
	CallStart_Exec->MakeLinkTo( EventDispatcher_LastThen );

	///////////////////////////////////////////////////////////////////////////////////
	//
	BreakAllNodeLinks( );
}

bool UK2Node_CreateLatentVisObject::CheckForErrors( const FKismetCompilerContext &CompilerContext ) const
{
	auto bError = Super::CheckForErrors( CompilerContext );

	// Verify a class is selected
	const auto Create_VisType = GetClassPin( );
	const auto VisTypeClass = (Create_VisType != nullptr) ? Cast< UClass >( Create_VisType->DefaultObject ) : nullptr;
	if ((Create_VisType == nullptr) || (Create_VisType->LinkedTo.IsEmpty( ) && (VisTypeClass == nullptr)))
	{
		CompilerContext.MessageLog.Error( *LOCTEXT( "MissingClass_Error", "Visualization node @@ must have a class specified." ).ToString( ), this );
		bError = true;
	}

	const auto LibraryClass = UActionVisKismetLibrary::StaticClass( );

	// Verify the expected spawn function exists and has the expected input parameters
	const auto CreateFunction = LibraryClass->FindFunctionByName( Create_FunctionName );
	if (CreateFunction != nullptr)
	{
		if (CreateFunction->FindPropertyByName( VisType_ParamName ) == nullptr)
		{
			CompilerContext.MessageLog.Error( *FText::Format( LOCTEXT( "MissingParam_Error", "Internal Vis node @@ error. Create function missing param {0}." ), FText::FromName( VisType_ParamName ) ).ToString( ), this );
			bError = true;
		}
		if (CreateFunction->FindPropertyByName( Settle_ParamName ) == nullptr)
		{
			CompilerContext.MessageLog.Error( *FText::Format( LOCTEXT( "MissingParam_Error", "Internal Vis node @@ error. Create function missing param {0}." ), FText::FromName( Settle_ParamName ) ).ToString( ), this );
			bError = true;
		}
		if (CreateFunction->FindPropertyByName( Finish_ParamName ) == nullptr)
		{
			CompilerContext.MessageLog.Error( *FText::Format( LOCTEXT( "MissingParam_Error", "Internal Vis node @@ error. Create function missing param {0}." ), FText::FromName( Finish_ParamName ) ).ToString( ), this );
			bError = true;
		}
		if (CreateFunction->FindPropertyByName( FinishError_ParamName ) == nullptr)
		{
			CompilerContext.MessageLog.Error( *FText::Format( LOCTEXT( "MissingParam_Error", "Internal Vis node @@ error. Create function missing param {0}." ), FText::FromName( FinishError_ParamName ) ).ToString( ), this );
			bError = true;
		}
	}
	else
	{
		CompilerContext.MessageLog.Error( *FText::Format( LOCTEXT( "MissingCreateFunction_Error", "Internal Vis node @@ error. Unable to find Create function {0}." ), FText::FromName( Create_FunctionName ) ).ToString( ), this );
		bError = true;
	}

	// Verify the Start function exists and has the param of the promised name
	const auto StartFunction = LibraryClass->FindFunctionByName( Start_FunctionName );
	if (StartFunction != nullptr)
	{
		if (StartFunction->FindPropertyByName( Start_ParamName ) == nullptr)
		{
			CompilerContext.MessageLog.Error( *FText::Format( LOCTEXT( "MissingStartParam_Error", "Internal Vis node @@ error. Unable to find Start Function param {0}." ), FText::FromName( Start_ParamName ) ).ToString( ), this );
			bError = true;
		}
	}
	else
	{
		CompilerContext.MessageLog.Error( *FText::Format( LOCTEXT( "MissingStartFunction_Error", "Internal Vis node @@ error. Unable to find Start function {0}." ), FText::FromName( Start_FunctionName ) ).ToString( ), this );
		bError = true;
	}

	// Warn if the settle param pin is used but the exec pin is not
	// TODO: This could still be an illegal graph where the use is not associated with the link to the exec
	const auto Create_Settle = GetSettlePin( );
	if (Create_Settle->LinkedTo.IsEmpty( ))
	{
		const auto Create_SettleVis = GetSettleVisPin( );
		if (!Create_SettleVis->LinkedTo.IsEmpty( ))
			CompilerContext.MessageLog.Error( *LOCTEXT( "SettleVis_Warning", "Visualization node @@ OnSettle param pin is used but exec pin is not." ).ToString( ), this );
	}

	// Warn if the finish param pin is used but the exec pin is not
	// TODO: This could still be an illegal graph where the use is not associated with the link to the exec
	const auto Create_Finish = GetFinishPin( );
	if (Create_Finish->LinkedTo.IsEmpty( ))
	{
		const auto Create_FinishVis = GetFinishVisPin( );
		if (!Create_FinishVis->LinkedTo.IsEmpty( ))
			CompilerContext.MessageLog.Error( *LOCTEXT( "FinishVis_Warning", "Visualization node @@ OnFinish param pin is used but exec pin is not." ).ToString( ), this );
	}

	// Warn if the finish-with-error param pin is used but the exec pin is not
	// TODO: This could still be an illegal graph where the use is not associated with the link to the exec
	const auto Create_FinishError = GetFinishWithErrorPin( );
	if (Create_FinishError->LinkedTo.IsEmpty( ))
	{
		const auto Create_FinishErrorMsg = GetErrorMessagePin( );
		if (!Create_FinishErrorMsg->LinkedTo.IsEmpty( ))
			CompilerContext.MessageLog.Error( *LOCTEXT( "ErrorMessage_Warning", "Visualization node @@ FinishWithError param pin is used but exec pin is not." ).ToString( ), this );
	}

	return bError;
}

void UK2Node_CreateLatentVisObject::CreatePinsForClass( UClass *InClass, TArray< UEdGraphPin* > *OutClassPins )
{
	Super::CreatePinsForClass( InClass, OutClassPins );

	StarfireK2Utilities::CreateEventDispatcherPins( InClass, this, OutClassPins, /*bMakeAdvanced*/ false );

	const auto ResultPin = GetResultPin( );

	GetSettleVisPin( )->PinType = ResultPin->PinType;
	SetPinToolTip( *GetSettleVisPin( ), LOCTEXT( "SettleVisPin_Tooltip", "The Visualization that has begun settling" ) );

	GetFinishVisPin( )->PinType = ResultPin->PinType;
	SetPinToolTip( *GetFinishVisPin( ), LOCTEXT( "FinishVisPin_Tooltip", "The Visualization that has completed" ) );
}

bool UK2Node_CreateLatentVisObject::IsSpawnVarPin( UEdGraphPin *Pin ) const
{
	// The built-in pins that always exist regardless of class selection
	static const TSet< FName > PinNames =
	{
		FinishPinName,
		FinishVisPinName,
		SettlePinName,
		SettleVisPinName,
		FinishWithErrorPinName,
		ErrorMessagePinName,
	};

	if (PinNames.Contains( Pin->PinName ))
		return false;

	return Super::IsSpawnVarPin( Pin );
}

UEdGraphPin* UK2Node_CreateLatentVisObject::GetFinishPin( ) const
{
	return FindPinChecked( FinishPinName );
}

UEdGraphPin* UK2Node_CreateLatentVisObject::GetFinishVisPin( ) const
{
	return FindPinChecked( FinishVisPinName );
}

UEdGraphPin* UK2Node_CreateLatentVisObject::GetSettlePin( ) const
{
	return FindPinChecked( SettlePinName );
}

UEdGraphPin* UK2Node_CreateLatentVisObject::GetSettleVisPin( ) const
{
	return FindPinChecked( SettleVisPinName );
}

UEdGraphPin* UK2Node_CreateLatentVisObject::GetFinishWithErrorPin( ) const
{
	return FindPinChecked( FinishWithErrorPinName );
}

UEdGraphPin* UK2Node_CreateLatentVisObject::GetErrorMessagePin( ) const
{
	return FindPinChecked( ErrorMessagePinName );
}

FName UK2Node_CreateLatentVisObject::GetCornerIcon( ) const
{
	return TEXT( "Graph.Latent.LatentIcon" );
}

#undef LOCTEXT_NAMESPACE