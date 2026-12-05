
#include "ActionVis/VisQueueComponent.h"

#include "ActionVis/Visualization.h"
#include "ActionVis/VisToggle.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(VisQueueComponent)

bool UVisQueueComponent::VisTick( float fDeltaT ) const
{
	ensure( State != EQueueState::Idle );

	MaybeStartVis( );

	auto Visualizations = Settling;
	for (const auto &Vis : Visualizations )
		Vis->Tick( fDeltaT );

	Visualizations = Active;
	for (const auto &Vis : Visualizations)
		Vis->Tick( fDeltaT );

	return (State == EQueueState::Idle);
}

void UVisQueueComponent::UpdateVisualizationState( UActionVisBase *Vis )
{
	const auto Visualization = Cast< UVisualization >( Vis );
	if (Visualization == nullptr)
		return; // Ignore VisTasks
	
	if (Visualization->IsFinished( ))
	{
		const auto Count = Settling.Remove( Visualization ) + Active.Remove( Visualization );
		ensureAlways( Count == 1 );

		if (Pending.IsEmpty( ) && Active.IsEmpty( ) && Settling.IsEmpty( ))
		{
			State = EQueueState::Idle;
			OnQueueStateChange.Execute( this );
		}
	}
	else if (Visualization->IsSettling( ))
	{
		const auto Count = Active.Remove( Visualization );
		ensureAlways( Count == 1 );

		Settling.Push( Visualization );

		if (Pending.IsEmpty( ) && Active.IsEmpty( ))
		{
			State = EQueueState::Settling;
			
			OnQueueStateChange.Execute( this );
		}
		else
		{
			MaybeStartVis( );
		}
	}
	else
	{
		ensureAlways( Visualization->IsExecuting( ) );

		const auto Count = Pending.Remove( Visualization );
		ensureAlways( Count == 1 );

		Active.Push( Visualization );

		if (State != EQueueState::Executing)
		{
			State = EQueueState::Executing;
			
			OnQueueStateChange.Execute( this );
		}
	}
}

void UVisQueueComponent::EngageToggles( UActionVisBase *Visualization, const TArray< TObjectPtr< UVisToggle > > &Toggles )
{
	for (const auto &Toggle : Toggles)
	{
		if (!IsValid(Toggle))
			continue;

		TArray< FToggleRefCount > ToggleRefCounts;
		ToggleCounts.MultiFind( Toggle->GetClass( ), ToggleRefCounts );

		// Find the specific ref-count for the toggle
		auto bFound = false;
		for (auto &RefCount : ToggleRefCounts)
		{
			if (!RefCount.ControlToggle->IsSameToggle( Toggle ))
				continue;

			bFound = true;
			RefCount.Refs.Push( Toggle );

			*ToggleCounts.FindPair( Toggle->GetClass( ), RefCount ) = RefCount;
		}

		if (!bFound)
		{
			Toggle->OnStart( );
			
			const FToggleRefCount NewRefCount = { Toggle, { Toggle } };

			ToggleCounts.Add( Toggle->GetClass( ), NewRefCount );
		}
	}
}

void UVisQueueComponent::DisengageToggles( UActionVisBase *Visualization )
{
	for (const auto &Toggle : Visualization->Toggles)
	{
		if (!IsValid(Toggle))
			continue;
		
		// Match the toggle ending type based on the state of the visualization
		if (Toggle->bEndOnSettle != Visualization->IsSettling( ))
			continue;
		
		TArray< FToggleRefCount > ToggleRefCounts;
		ToggleCounts.MultiFind( Toggle->GetClass( ), ToggleRefCounts );

		// Find the specific ref-count for the toggle
		for (auto &RefCount : ToggleRefCounts)
		{
			if (!RefCount.ControlToggle->IsSameToggle( Toggle ))
				continue;

			RefCount.Refs.Remove( Toggle );
			if (RefCount.Refs.IsEmpty( ))
			{
				RefCount.ControlToggle->OnFinished( );

				ToggleCounts.RemoveSingle( Toggle->GetClass( ), RefCount );
			}
			else
			{
				if (RefCount.ControlToggle == Toggle)
				{
					// The ending toggle is the ControlToggle, but we have a ref count > 0
					// Move the control toggle to replace the next toggle (presumably of the following visualization)
					// This requires re-outering the control toggle to the vis that owns the next toggle (since they are instanced objects)
					// This process allows the toggles to maintain state.
					// If Rename becomes prohibitive for some reason, copying properties (all or subset) may also be possible
					
					const auto ReplacedToggle = RefCount.Refs[ 0 ];
					RefCount.Refs[ 0 ] = Toggle;

					const auto ToggleOwner = CastChecked< UActionVisBase >( ReplacedToggle->GetOuter( ) );
					const int ToggleIndex = ToggleOwner->Toggles.Find( ReplacedToggle );
					check( ToggleIndex != INDEX_NONE );

					ToggleOwner->Toggles[ ToggleIndex ] = Toggle;

					constexpr auto Flags = REN_DontCreateRedirectors | REN_NonTransactional;
					Toggle->Rename( nullptr, ToggleOwner, Flags );
				}

				*ToggleCounts.FindPair( Toggle->GetClass( ), RefCount ) = RefCount;
			}

			break;
		}
	}
}

void UVisQueueComponent::AddVisualization( UVisualization *NewVis )
{
	if (!ensureAlways( NewVis != nullptr ))
		return;

	Pending.HeapPush( NewVis, UVisualization::HeapPredicate );

	if ((State == EQueueState::Executing) || (State == EQueueState::Paused))
		return;

	State = EQueueState::Executing;
			
	OnQueueStateChange.Execute( this );
}

void UVisQueueComponent::AddReferencedObjects( UObject *InThis, FReferenceCollector &Collector )
{
	Super::AddReferencedObjects( InThis, Collector );

	UVisQueueComponent* QueueComponent = CastChecked< UVisQueueComponent >( InThis );
	for (auto &Entry : QueueComponent->ToggleCounts)
	{
		Collector.AddReferencedObject( Entry.Key, InThis );
		Collector.AddReferencedObject( Entry.Value.ControlToggle, InThis );
		Collector.AddReferencedObjects( Entry.Value.Refs, InThis );
	}
}

void UVisQueueComponent::MaybeStartVis( ) const
{
	const auto Paused = (State == EQueueState::Paused) || GetWorld()->IsPaused();
	if (Active.IsEmpty( ) && !Pending.IsEmpty( ) && !Paused)
		Pending[ 0 ]->Start( );
}
