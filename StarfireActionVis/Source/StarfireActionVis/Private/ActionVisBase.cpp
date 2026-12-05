
#include "ActionVisBase.h"

#include "ActionVis/VisQueueComponent.h"
#include "ActionVis/VisTask.h"
#include "ActionVis/VisToggle.h"
#include "Module/StarfireActionVis.h"

// Starfire Utilities
#include "Misc/LatentAction_Polling.h"

// Core UObject
#include "Misc/DataValidation.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ActionVisBase)

void UActionVisBase::Initialize( )
{
	OnInitialize( );
}

void UActionVisBase::Start( )
{
	if (ensureAlways( State == EVisState::Pending ))
	{
		State = EVisState::Executing;

		const auto Queue = GetQueueComponent();
		check( Queue );

		Queue->EngageToggles( this, Toggles );

		OnStart( );
		ensureAlways( State == EVisState::Executing );

		OnVisStateChange.Broadcast( this );

		Queue->UpdateVisualizationState( this );

		bFinishedStarting = true;
	}
}

void UActionVisBase::Tick( float fDeltaT )
{
	if (!IsExecuting( ))
		return;

	OnTick( fDeltaT );

	for (const auto &Task : Tasks)
		Task->Tick( fDeltaT );
}

void UActionVisBase::SettleVisualization( )
{
	SettleVisualization( false );
}

void UActionVisBase::SettleVisualization( bool bSkipStateBroadcast )
{
	if (ensureAlways( State == EVisState::Executing ))
	{
		State = EVisState::Settling;

		OnSettle( );

		if (!bSkipStateBroadcast)
			OnVisStateChange.Broadcast( this );

		const auto Queue = GetQueueComponent( );
		check( Queue );

		Queue->DisengageToggles( this );
		
		Queue->UpdateVisualizationState( this );
	}
}

void UActionVisBase::FinishVisualization( bool bSkipStateBroadcast )
{
	if (IsFinished( ))
		return; // No duplicate finishes

	// maybe delay the finish one frame so we don't screw up the order of the state machine changes/broadcasts
	if (!bFinishedStarting)
	{
		GetWorld( )->GetTimerManager( ).SetTimerForNextTick( [ this ]( ) -> void
		{
			FinishVisualization( );
		} );

		return;
	}
	
	if (State == EVisState::Executing)
		SettleVisualization( bSkipStateBroadcast );

	State = EVisState::Finished;

	OnFinished( );

	for (const auto &Task : Tasks)
	{
		if (Task->IsExecuting( ))
			Task->FinishVisualization( true );
	}

	// If told to quit by owner, we shouldn't kick off any further functionality
	if (!bSkipStateBroadcast)
		OnVisStateChange.Broadcast( this );

	const auto Queue = GetQueueComponent( );
	check( Queue );

	Queue->DisengageToggles( this );
	
	Queue->UpdateVisualizationState( this );
}

void UActionVisBase::FinishWithError( const FString &Error )
{
	// maybe delay the finish one frame so we don't screw up the order of the state machine changes/broadcasts
	if (!bFinishedStarting)
	{
		GetWorld( )->GetTimerManager( ).SetTimerForNextTick( [ this, Error ]( ) -> void
		{
			FinishWithError( Error );
		} );

		return;
	}
	
	if (ensureAlways( IsExecuting( ) ))
	{
		FinishVisualization( );
		
		ErrorDescription = Error;

		UE_LOG( LogStarfireActionVis, Warning, TEXT( "Vis '%s' encountered an error and aborted: %s" ), *GetClass( )->GetName(), *ErrorDescription );

		State = EVisState::Error;
		OnVisStateChange.Broadcast( this );
	}
}

void UActionVisBase::OnInitialize_Implementation( )
{
	// Nothing to do
}

void UActionVisBase::OnStart_Implementation( )
{
	FinishVisualization( );
}

void UActionVisBase::OnTick_Implementation( float fDeltaT )
{
	// Nothing to do
}

void UActionVisBase::OnSettle_Implementation( )
{
	// Nothing to do
}

void UActionVisBase::OnFinished_Implementation( )
{
	// Nothing to do
}

UWorld* UActionVisBase::GetWorld( ) const
{
	if (const auto ComponentOuter = Cast< UActorComponent >( GetOuter( ) ))
		return ComponentOuter->GetWorld( );
	
	if (const auto VisOuter = Cast< UActionVisBase >( GetOuter( ) ))
		return VisOuter->GetWorld( );

	return nullptr;
}

UVisQueueComponent* UActionVisBase::GetQueueComponent( ) const
{
	if (const auto ComponentOuter = Cast< UVisQueueComponent >( GetOuter( ) ))
	{
		return ComponentOuter;
	}

	const auto VisOuter = CastChecked< UActionVisBase >( GetOuter( ) );
	return VisOuter->GetQueueComponent( );
}

void UActionVisBase::AddTask( UVisTask *NewTask )
{
	check( NewTask != nullptr );
	check( NewTask->GetOuter( ) == this)
	
	ensureAlways( IsExecuting( ) );

	Tasks.Push( NewTask );
	NewTask->Start( );
}

bool UActionVisBase::AreTasksFinished( ) const
{
	for (const auto &Task : Tasks)
	{
		if (Task->IsExecuting( ))
			return false;
	}

	return true;
}

void UActionVisBase::AddToggle( UVisToggle *NewToggle )
{
	check( NewToggle != nullptr );
	check( NewToggle->GetOuter( ) == this );

	ensureAlways( State == EVisState::Executing );

	Toggles.Push( NewToggle );

	const auto Queue = GetQueueComponent();
	check( Queue );

	Queue->EngageToggles( this, { NewToggle } );
}

void UActionVisBase::FinishVisualization_BP( FLatentActionInfo ActionInfo, bool WaitOnTaskCompletions )
{
	if (WaitOnTaskCompletions && !AreTasksFinished( ))
	{
		const auto CheckFinished = FLatentAction_Polling::CheckFinishDelegate::CreateUObject( this, &UActionVisBase::AreTasksFinished );
		const auto OnChildrenFinished = FLatentAction_Polling::OnFinishDelegate::CreateUObject( this, &UActionVisBase::FinishVisualization, false );

		FLatentAction_Polling::Create( this, ActionInfo, CheckFinished, OnChildrenFinished );
	}
	else
	{
		// Add a latent action to fire the out pin at the earliest possible time
		const auto ForceLambda = [ ]( ) -> bool { return true; };
		const bool ActionAdded = FLatentAction_Polling::Create( this, ActionInfo, FLatentAction_Polling::CheckFinishDelegate::CreateLambda( ForceLambda ) );

		// If the latent action could not be added it means a latent action has already been created with the ID from LatentInfo.UUID, and we shouldn't do anything else.
		// Finish the visualization immediately
		if (ActionAdded)
			FinishVisualization( );
	}
}

#if WITH_EDITOR
EDataValidationResult UActionVisBase::IsDataValid( FDataValidationContext &Context ) const
{
	EDataValidationResult Result = EDataValidationResult::Valid;

	for (const auto Toggle : Toggles)
	{
		if (Toggle == nullptr)
		{
			Context.AddError( INVTEXT( "Null entry found in Toggles array." ) );
			Result = EDataValidationResult::Invalid;
		}
		else if (Toggle->IsDataValid( Context ) == EDataValidationResult::Invalid)
		{
			Result = EDataValidationResult::Invalid;
		}
	}

	return Result;
}

TArray< FName > UActionVisBase::GetDefaultEventNames( )
{
	const TArray< FName > EventNames =
	{
		GET_FUNCTION_NAME_CHECKED( UActionVisBase, OnInitialize ),
		GET_FUNCTION_NAME_CHECKED( UActionVisBase, OnStart ),
		GET_FUNCTION_NAME_CHECKED( UActionVisBase, OnTick ),
		GET_FUNCTION_NAME_CHECKED( UActionVisBase, OnSettle ),
		GET_FUNCTION_NAME_CHECKED( UActionVisBase, OnFinished ),
	};

	return EventNames;
}
#endif
