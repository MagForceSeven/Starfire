
#include "K2Node_CreateVisToggle.h"

#include "ActionVisBase.h"
#include "ActionVis/VisToggle.h"
#include "ActionVisKismetLibrary.h"

// Unreal Ed
#include "Kismet2/BlueprintEditorUtils.h"

// Blueprint Graph
#include "K2Node_CallFunction.h"

// Kismet Compiler
#include "KismetCompiler.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(K2Node_CreateVisToggle)

#define LOCTEXT_NAMESPACE "K2Node_ExecuteVisualization"

UK2Node_CreateVisToggle::UK2Node_CreateVisToggle( )
{
	NodeTooltip = LOCTEXT( "NodeTooltip", "Create and start a new visualization toggle." );
}

void UK2Node_CreateVisToggle::ExpandNode( FKismetCompilerContext &CompilerContext, UEdGraph *SourceGraph )
{
	Super::ExpandNode( CompilerContext, SourceGraph );

	if (CheckForErrors( CompilerContext ))
	{
		BreakAllNodeLinks( );

		return;
	}

	///////////////////////////////////////////////////////////////////////////////////
	// Cache off versions of all our important pins
	const auto Create_ClassPin = GetClassPin( );

	const auto Create_Exec = GetExecPin( );
	const auto Create_Then = GetThenPin( );
	const auto Create_Result = GetResultPin( );

	///////////////////////////////////////////////////////////////////////////////////
	// Call a function to create an instance of a toggle
	static const auto Create_FunctionName = GET_FUNCTION_NAME_CHECKED( UActionVisKismetLibrary, CreateToggle );
	static const FName VisType_ParamName( TEXT( "ToggleType" ) );

	const auto CallCreate = CompilerContext.SpawnIntermediateNode< UK2Node_CallFunction >( this, SourceGraph );
	CallCreate->FunctionReference.SetExternalMember( Create_FunctionName, UActionVisKismetLibrary::StaticClass( ) );
	CallCreate->AllocateDefaultPins( );

	const auto CallCreate_Exec = CallCreate->GetExecPin( );
	const auto CallCreate_Result = CallCreate->GetReturnValuePin( );

	const auto CallCreate_VisType = CallCreate->FindPinChecked( VisType_ParamName );

	CompilerContext.MovePinLinksToIntermediate( *Create_Exec, *CallCreate_Exec );

	CompilerContext.MovePinLinksToIntermediate( *Create_ClassPin, *CallCreate_VisType );

	CallCreate_Result->PinType = Create_Result->PinType;
	CompilerContext.MovePinLinksToIntermediate( *Create_Result, *CallCreate_Result );

	///////////////////////////////////////////////////////////////////////////////////
	// Call a function to start the toggle behavior
	static const auto Start_FunctionName = GET_FUNCTION_NAME_CHECKED( UActionVisKismetLibrary, StartToggle );
	static const FName Toggle_ParamName( TEXT( "VisToggle" ) );

	const auto CallStart = CompilerContext.SpawnIntermediateNode< UK2Node_CallFunction >( this, SourceGraph );
	CallStart->FunctionReference.SetExternalMember( Start_FunctionName, UActionVisKismetLibrary::StaticClass( ) );
	CallStart->AllocateDefaultPins( );

	const auto CallStart_Exec = CallStart->GetExecPin( );
	const auto CallStart_Then = CallStart->GetThenPin( );

	const auto CallStart_Vis = CallStart->FindPinChecked( Toggle_ParamName );

	CallCreate_Result->MakeLinkTo( CallStart_Vis );
	CompilerContext.MovePinLinksToIntermediate( *Create_Then, *CallStart_Then );
	
	//////////////////////////////////////////////////////////////////////////
	// Create the nodes for assigning to all the 'ExposeOnSpawn' members of the Toggle
	const auto SpawnSetters_LastThen = FKismetCompilerUtilities::GenerateAssignmentNodes( CompilerContext, SourceGraph, CallCreate, this, CallCreate_Result, GetClassToSpawn( ) );

	//////////////////////////////////////////////////////////////////////////
	// Append the call to the start function to the end of the member assignments
	CallStart_Exec->MakeLinkTo( SpawnSetters_LastThen );

	///////////////////////////////////////////////////////////////////////////////////
	//
	BreakAllNodeLinks( );
}

bool UK2Node_CreateVisToggle::CheckForErrors( const FKismetCompilerContext &CompilerContext ) const
{
	auto bError = Super::CheckForErrors( CompilerContext );

	// Verify a class is selected
	const auto Execute_VisType = GetClassPin( );
	const auto VisTypeClass = (Execute_VisType != nullptr) ? Cast< UClass >( Execute_VisType->DefaultObject ) : nullptr;
	if ((Execute_VisType == nullptr) || (Execute_VisType->LinkedTo.IsEmpty( ) && (VisTypeClass == nullptr)))
	{
		CompilerContext.MessageLog.Error( *LOCTEXT( "MissingClass_Error", "Execute Visualization node @@ must have a class specified." ).ToString( ), this );
		bError = true;
	}

	return bError;
}

bool UK2Node_CreateVisToggle::IsCompatibleWithGraph( const UEdGraph *TargetGraph ) const
{
	if (!Super::IsCompatibleWithGraph( TargetGraph ))
		return false;

	const auto Blueprint = FBlueprintEditorUtils::FindBlueprintForGraph( TargetGraph );
	const auto BlueprintParentType = Blueprint ? Blueprint->ParentClass : nullptr;

	if (BlueprintParentType == nullptr)
		return false;

	// Only allow toggles on in the Visualizations & VisTask blueprints
	return BlueprintParentType->IsChildOf< UActionVisBase >( );
}

FText UK2Node_CreateVisToggle::GetBaseNodeTitle( ) const
{
	return LOCTEXT( "BaseTitle", "Create Vis Toggle" );
}

FText UK2Node_CreateVisToggle::GetNodeTitleFormat( ) const
{
	return LOCTEXT( "TitleFormat", "Create Vis Toggle\n{ClassName}" );
}

UClass* UK2Node_CreateVisToggle::GetClassPinBaseClass( ) const
{
	return UVisToggle::StaticClass( );
}

#undef LOCTEXT_NAMESPACE