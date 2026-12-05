
#include "ActionVis/VisManager.h"

#include "DefaultVisQueueActor.h"
#include "StarfireActionVisSettings.h"
#include "Module/StarfireActionVis.h"

#include "ActionVis/VisQueueComponent.h"
#include "ActionVis/Visualization.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(VisManager)

UE_DEFINE_GAMEPLAY_TAG_COMMENT( UVisManager::PrioritiesRootTag, "Vis.Priority", "The root tag for priorities that order visualizations." );

UVisQueueComponent* UVisManager::GetVisQueue( ) const
{
	return DefaultVisQueue;
}

bool UVisManager::IsBusy( ) const
{
	for (const auto &Queue : ActiveQueues)
	{
		if (Queue->State == UVisQueueComponent::EQueueState::Executing)
			return true;
	}

	return false;
}

bool UVisManager::IsRunning( ) const
{
	return !ActiveQueues.IsEmpty( );
}

bool UVisManager::IsIdle( ) const
{
	return ActiveQueues.IsEmpty( );
}

void UVisManager::PauseVisualizations( const UObject *WorldContext )
{
	if (PauseContexts.IsEmpty( ))
		DefaultVisQueue->State = UVisQueueComponent::EQueueState::Paused;

	ensureAlways( !PauseContexts.Contains( WorldContext ) );
	PauseContexts.Add(WorldContext);
}

void UVisManager::ResumeVisualizations( const UObject *WorldContext )
{
	if (!PauseContexts.Contains( WorldContext ))
		return;
	
	PauseContexts.Remove( WorldContext );

	if (!PauseContexts.IsEmpty( ))
		return;

	if (!DefaultVisQueue->Active.IsEmpty( ))
		DefaultVisQueue->State = UVisQueueComponent::EQueueState::Executing;
	else if (!DefaultVisQueue->Settling.IsEmpty( ))
		DefaultVisQueue->State = UVisQueueComponent::EQueueState::Settling;
	else
		DefaultVisQueue->State = UVisQueueComponent::EQueueState::Idle;
	
	DefaultVisQueue->MaybeStartVis( );
}

UVisualization* UVisManager::CreateVisualization( const TSubclassOf< UVisualization > &VisType ) const
{
	return CreateVisualization_Internal( VisType.Get( ) );
}

UVisualization* UVisManager::CreateVisualization_Internal( const UClass *VisType ) const
{
	check( VisType != nullptr );
	check( VisType->IsChildOf< UVisualization >( ) );

	const auto VisQueue = GetVisQueue( );

	const auto NewVis = NewObject< UVisualization >( VisQueue, VisType );

	const auto Settings = GetDefault< UStarfireActionVisSettings >( );
	check( Settings != nullptr );

	NewVis->Priority = Settings->TagPriorities.Find( NewVis->VisPriority );
	if (NewVis->Priority == INDEX_NONE)
		NewVis->Priority = Settings->TagPriorities.Find( UVisualization::DefaultPriority );

	return NewVis;
}

// ReSharper disable once CppMemberFunctionMayBeStatic
void UVisManager::QueueVisualization( UVisualization *Visualization )
{
	check( Visualization != nullptr );

	Visualization->Initialize( );

	const auto VisQueue = CastChecked< UVisQueueComponent >( Visualization->GetOuter( ) );

	VisQueue->AddVisualization( Visualization );
}

UVisualization* UVisManager::StartVisualization( const TSubclassOf< UVisualization > &VisType )
{
	const auto Vis = CreateVisualization_Internal( VisType );

	QueueVisualization( Vis );

	return Vis;
}

void UVisManager::Tick( float DeltaTime )
{
	Super::Tick(DeltaTime);

	for (int idx = ActiveQueues.Num( ) - 1; idx >= 0; --idx)
	{
		if (ActiveQueues[ idx ]->VisTick( DeltaTime ))
			ActiveQueues.RemoveAt( idx );
	}
}

bool UVisManager::IsTickable( ) const
{
	return !ActiveQueues.IsEmpty( );
}

void UVisManager::OnWorldBeginPlay( UWorld &InWorld )
{
	Super::OnWorldBeginPlay( InWorld );

	const auto Settings = GetDefault< UStarfireActionVisSettings >( );

	if (Settings->DefaultVisQueueActorClass.IsNull( ))
	{
		SpawnDefaultVisActor( InWorld );
	}
	else if (const auto ActorClass = Settings->DefaultVisQueueActorClass.LoadSynchronous( ))
	{
		const auto DefaultActor = InWorld.SpawnActor< AActor >( ActorClass );
		check( DefaultActor != nullptr );

		DefaultVisQueue = DefaultActor->GetComponentByClass< UVisQueueComponent >( );
		if (DefaultVisQueue == nullptr)
		{
			UE_LOG( LogStarfireActionVis, Warning, TEXT( "Default Vis Actor class '%s' does not contain a VisQueueComponent. Reverting to built-in Actor class." ), *Settings->DefaultVisQueueActorClass.GetAssetName( ) );
			SpawnDefaultVisActor( InWorld );
		}
	}
	else
	{
		UE_LOG( LogStarfireActionVis, Warning, TEXT( "Unable to load Vis Actor class '%s' to act as default VisQueue. Reverting to built-in Actor class." ), *Settings->DefaultVisQueueActorClass.GetAssetName( ) );
		SpawnDefaultVisActor( InWorld );
	}

	DefaultVisQueue->OnQueueStateChange.BindUObject( this, &UVisManager::HandleQueueStateChange );
}

void UVisManager::SpawnDefaultVisActor( UWorld& InWorld )
{
	const auto DefaultActor = InWorld.SpawnActor< ADefaultVisQueueActor >( );
	check( DefaultActor != nullptr );

	DefaultVisQueue = DefaultActor->GetComponentByClass< UVisQueueComponent >( );
	check(DefaultVisQueue != nullptr);
}

void UVisManager::HandleQueueStateChange( UVisQueueComponent* VisQueue )
{
	switch (VisQueue->State)
	{
		case UVisQueueComponent::EQueueState::Idle:
		{
			ActiveQueues.Remove( VisQueue );

			if (!PauseContexts.IsEmpty( ))
				VisQueue->State = UVisQueueComponent::EQueueState::Paused;
		} break;

		case UVisQueueComponent::EQueueState::Executing: ActiveQueues.AddUnique( VisQueue );
			break;

		case UVisQueueComponent::EQueueState::Settling:
			break;

		case UVisQueueComponent::EQueueState::Paused:
			break;
	}
}

#include "Misc/ExecSF.h"
#include "Algo/ForEach.h"

using namespace ExecSF_Params;
struct FVisManagerExecs : public FExecSF
{
	FVisManagerExecs( )
	{
		AddExec( TEXT( "Starfire.ActionVis.DumpVisualizationState" ), TEXT( "Dump the current state of the visualizations to the console & log" ), FExecDelegate::CreateStatic( &FVisManagerExecs::DumpState ) );
		AddExec( TEXT( "Starfire.ActionVis.StopCurrentVis" ), TEXT( "End the currently active visualization" ), FExecDelegate::CreateStatic( &FVisManagerExecs::StopCurrent ) );
		AddExec( TEXT( "Starfire.ActionVis.FlushVisQueue" ), TEXT( "End all active visualizations" ), FExecDelegate::CreateStatic( &FVisManagerExecs::FlushAll ) );
	}

	static void DumpState( const UWorld *World, const TCHAR *Cmd, FOutputDevice &Ar )
	{
		const auto VisManager = UVisManager::GetSubsystem( World );
		if (VisManager == nullptr)
		{
			Ar.Log( TEXT("No VisManager Subsystem available") );
			return;
		}

		static const FString StateNames[ ] = { "Idle", "Executing", "Settling", "Paused" };

		const auto Vis = VisManager->DefaultVisQueue;
		Ar.Logf( TEXT("Vis State: %s"), *StateNames[ (int)Vis->State ] );

		auto Render = [ &Ar ]( const TObjectPtr< UVisualization > &Visualization )
		{
			Ar.Logf( TEXT( "     %s - %s" ), *Visualization->GetClass( )->GetName( ), *Visualization->VisPriority.ToString( ) );
		};

		if (!Vis->Active.IsEmpty( ))
		{
			Ar.Log( TEXT("Executing:") );
			Algo::ForEach( Vis->Active, Render );
		}

		if (!Vis->Pending.IsEmpty( ))
		{
			Ar.Log( TEXT("Pending:") );
			Algo::ForEach( Vis->Pending, Render );
		}

		if (!Vis->Settling.IsEmpty( ))
		{
			Ar.Log( TEXT("Settling:") );
			Algo::ForEach( Vis->Settling, Render );
		}
	}

	static void StopCurrent( const UWorld *World, const TCHAR *Cmd, FOutputDevice &Ar )
	{
		const auto VisManager = UVisManager::GetSubsystem( World );
		if (VisManager == nullptr)
		{
			Ar.Log( TEXT("No VisManager Subsystem available") );
			return;
		}

		const auto VisQueue = VisManager->DefaultVisQueue;
		const auto ActiveCopy = VisQueue->Active;
		for (const auto &Vis : ActiveCopy )
			Vis->FinishWithError( TEXT("Terminated by User") );

		VisQueue->Active.Empty( );
	}

	static void FlushAll( const UWorld *World, const TCHAR *Cmd, FOutputDevice &Ar )
	{
		const auto VisManager = UVisManager::GetSubsystem( World );
		if (VisManager == nullptr)
		{
			Ar.Log( TEXT("No VisManager Subsystem available") );
			return;
		}

		const auto VisQueue = VisManager->DefaultVisQueue;

		// Clear first so that ending Active visualizations won't start something that's pending
		VisQueue->Pending.Empty( );

		const auto ActiveCopy = VisQueue->Active;
		for (const auto &Vis : ActiveCopy )
			Vis->FinishWithError( TEXT("Terminated by User") );

		VisQueue->Active.Empty( );
	}

} GVisManagerExecs;