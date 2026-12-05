
#include "K2Node_QueueVisualization.h"

#include "ActionVis/Visualization.h"
#include "ActionVis/VisToggle.h"
#include "ActionVisKismetLibrary.h"

// Unreal Ed
#include "Kismet2/BlueprintEditorUtils.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(K2Node_QueueVisualization)

#define LOCTEXT_NAMESPACE "K2Node_ExecuteVisualization"

UK2Node_QueueVisualization::UK2Node_QueueVisualization( )
{
	NodeTooltip = LOCTEXT( "NodeTooltip", "Create and queue a new Visualization." );

	Create_FunctionName = GET_FUNCTION_NAME_CHECKED( UActionVisKismetLibrary, CreateVisualization );
	Start_FunctionName = GET_FUNCTION_NAME_CHECKED( UActionVisKismetLibrary, QueueVisualization );
	Start_ParamName = FName("Visualization");
}

void UK2Node_QueueVisualization::AllocateDefaultPins( )
{
	Super::AllocateDefaultPins( );

	const auto ResultPin = GetResultPin( );
	ResultPin->PinFriendlyName = LOCTEXT( "ResultPin_FriendlyName", "Visualization" );
	SetPinToolTip( *ResultPin, LOCTEXT( "ResultPin_ToolTip", "The instance of a Visualization that has been queued" ) );
}

bool UK2Node_QueueVisualization::IsCompatibleWithGraph( const UEdGraph* TargetGraph ) const
{
	if (!Super::IsCompatibleWithGraph( TargetGraph ))
		return false;

	// Latent, so only allow on Event Graphs and macro graphs
	const auto GraphSchema = TargetGraph->GetSchema( );
	const auto GraphType = GraphSchema->GetGraphType( TargetGraph );
	if ((GraphType != EGraphType::GT_Ubergraph) && (GraphType != EGraphType::GT_Macro))
		return false;

	const auto Blueprint = FBlueprintEditorUtils::FindBlueprintForGraph( TargetGraph );
	const auto BlueprintParentType = Blueprint ? Blueprint->ParentClass : nullptr;

	if (BlueprintParentType == nullptr)
		return false;

	// Can't queue visualizations from visualizations or vis tasks
	if (BlueprintParentType->IsChildOf< UActionVisBase >( ))
		return false;

	// Can't queue visualizations from a toggle
	if (BlueprintParentType->IsChildOf< UVisToggle >( ))
		return false;

	return true;
}

FText UK2Node_QueueVisualization::GetBaseNodeTitle( ) const
{
	return LOCTEXT( "BaseTitle", "Queue Visualization" );
}

FText UK2Node_QueueVisualization::GetNodeTitleFormat( ) const
{
	return LOCTEXT( "TitleFormat", "Queue Visualization\n{ClassName}" );
}

UClass* UK2Node_QueueVisualization::GetClassPinBaseClass( ) const
{
	return UVisualization::StaticClass( );
}

#undef LOCTEXT_NAMESPACE