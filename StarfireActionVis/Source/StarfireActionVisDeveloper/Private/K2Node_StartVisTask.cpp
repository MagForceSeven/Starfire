
#include "K2Node_StartVisTask.h"

#include "ActionVis/VisTask.h"

#include "ActionVisKismetLibrary.h"

// Unreal Ed
#include "Kismet2/BlueprintEditorUtils.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(K2Node_StartVisTask)

#define LOCTEXT_NAMESPACE "K2Node_ExecuteVisualization"

UK2Node_StartVisTask::UK2Node_StartVisTask( )
{
	NodeTooltip = LOCTEXT( "NodeTooltip", "Create and start a new Visualization Task." );

	Create_FunctionName = GET_FUNCTION_NAME_CHECKED( UActionVisKismetLibrary, CreateVisTask );
	Start_FunctionName = GET_FUNCTION_NAME_CHECKED( UActionVisKismetLibrary, ExecuteVisTask );
	Start_ParamName = FName("VisTask");
}

void UK2Node_StartVisTask::AllocateDefaultPins( )
{
	Super::AllocateDefaultPins( );

	const auto ResultPin = GetResultPin( );
	ResultPin->PinFriendlyName = LOCTEXT( "ResultPin_FriendlyName", "Task" );
	SetPinToolTip( *ResultPin, LOCTEXT( "ResultPin_ToolTip", "The VisTask that has been requested to be started" ) );
}

bool UK2Node_StartVisTask::IsCompatibleWithGraph( const UEdGraph *TargetGraph ) const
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

	// Only allow tasks from visualizations or other vis tasks
	return BlueprintParentType->IsChildOf< UActionVisBase >( );
}

FText UK2Node_StartVisTask::GetBaseNodeTitle( ) const
{
	return LOCTEXT( "BaseTitle", "Start Vis Task" );
}

FText UK2Node_StartVisTask::GetNodeTitleFormat( ) const
{
	return LOCTEXT( "TitleFormat", "Start Vis Task\n{ClassName}" );
}

UClass* UK2Node_StartVisTask::GetClassPinBaseClass( ) const
{
	return UVisTask::StaticClass( );
}

#undef LOCTEXT_NAMESPACE