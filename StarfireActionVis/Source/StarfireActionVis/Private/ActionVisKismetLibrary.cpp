
#include "ActionVisKismetLibrary.h"

#include "ActionVis/VisManager.h"
#include "ActionVis/Visualization.h"
#include "ActionVis/VisTask.h"
#include "ActionVis/VisToggle.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ActionVisKismetLibrary)

static void BindVisDelegates( UActionVisBase *Vis, const UActionVisKismetLibrary::FOnVisFinished &OnFinished, const UActionVisKismetLibrary::FOnVisFinished &OnSettle, const UActionVisKismetLibrary::FOnVisError &OnError )
{
	if (OnFinished.IsBound( ))
	{
		Vis->OnVisStateChange.AddLambda( [ OnFinished ]( UActionVisBase *Vis ) -> void
		{
			if (Vis->IsFinished( ))
				OnFinished.ExecuteIfBound( Vis );
		});
	}

	if (OnSettle.IsBound( ))
	{
		Vis->OnVisStateChange.AddLambda( [ OnSettle ]( UActionVisBase *Vis ) -> void
		{
			if (Vis->IsSettling( ))
				OnSettle.ExecuteIfBound( Vis );
		});
	}

	if (OnError.IsBound( ))
	{
		Vis->OnVisStateChange.AddLambda( [ OnError ]( UActionVisBase *Vis ) -> void
		{
			const auto Error = Vis->GetErrorDescription( );
			if (Vis->IsFinished( ) && !Error.IsEmpty( ))
				OnError.ExecuteIfBound( Error );
		});
	}
}

UVisualization* UActionVisKismetLibrary::CreateVisualization( const UObject *WorldContext, TSubclassOf< UVisualization > VisType, FOnVisFinished OnFinished, FOnVisFinished OnSettle, FOnVisError OnError )
{
	check( WorldContext != nullptr );
	check( !WorldContext->IsA< UActionVisBase >( ) );
	check( !WorldContext->IsA< UVisToggle >( ) );
	check( VisType != nullptr );

	const auto Manager = UVisManager::GetSubsystem( WorldContext );

	const auto NewVis = Manager->CreateVisualization( VisType );

	BindVisDelegates( NewVis, OnFinished, OnSettle, OnError );

	return NewVis;
}

void UActionVisKismetLibrary::QueueVisualization( UVisualization *Visualization )
{
	check( Visualization != nullptr );

	const auto Manager = UVisManager::GetSubsystem( Visualization );
	Manager->QueueVisualization( Visualization );
}

UVisTask* UActionVisKismetLibrary::CreateVisTask( UObject *WorldContext, TSubclassOf< UVisTask > VisType, FOnVisFinished OnFinished, FOnVisFinished OnSettle, FOnVisError OnError )
{
	check( WorldContext != nullptr );
	check( WorldContext->IsA< UActionVisBase >( ) );
	check( VisType != nullptr );

	const auto NewTask = NewObject< UVisTask >( WorldContext, VisType.Get( ) );

	BindVisDelegates( NewTask, OnFinished, OnSettle, OnError );
	
	return NewTask;
}

void UActionVisKismetLibrary::ExecuteVisTask( UVisTask *VisTask )
{
	check( VisTask != nullptr );

	VisTask->Initialize( );

	const auto VisContext = CastChecked< UActionVisBase >( VisTask->GetOuter( ) );

	VisContext->AddTask( VisTask );
}

UVisToggle* UActionVisKismetLibrary::CreateToggle( UObject *WorldContext, TSubclassOf< UVisToggle > ToggleType )
{
	check( WorldContext != nullptr );
	check( WorldContext->IsA< UActionVisBase >( ) );
	check( ToggleType != nullptr );

	const auto NewToggle = NewObject< UVisToggle >( WorldContext, ToggleType.Get( ) );

	return NewToggle;
}

void UActionVisKismetLibrary::StartToggle( UVisToggle *VisToggle )
{
	check( VisToggle != nullptr );

	const auto VisOuter = CastChecked< UActionVisBase >( VisToggle->GetOuter( ) );

	VisOuter->AddToggle( VisToggle );
}
