
#pragma once

#include "Components/ActorComponent.h"

#include "VisQueueComponent.generated.h"

class UVisualization;
class UActionVisBase;
class UVisToggle;

// Collection of active visualizations that should visualize serially
UCLASS( NotBlueprintable )
class STARFIREACTIONVIS_API UVisQueueComponent final : public UActorComponent
{
	GENERATED_BODY( )
public:
	// Add a new visualization to the queue. Maybe start visualizing
	void AddVisualization( UVisualization *NewVis );

	// UObject API
	static void AddReferencedObjects( UObject *InThis, FReferenceCollector &Collector );

private:
	friend struct FVisManagerExecs;

	// Possible states of the queue
	enum class EQueueState
	{
		Idle,
		Executing,
		Settling,
		Paused,
	};

	// Current state of the queue
	EQueueState State = EQueueState::Idle;

	// Hook for the component changing state
	DECLARE_DELEGATE_OneParam( FOnQueueStateChange, UVisQueueComponent* );
	FOnQueueStateChange OnQueueStateChange;

	// Attempt to start a pending visualization if there are no active visualizations
	void MaybeStartVis( ) const;

	// Collection of visualizations that have yet to start
	UPROPERTY( )
	TArray< TObjectPtr< UVisualization > > Pending;

	// Collection of visualizations that are actively running
	UPROPERTY( )
	TArray< TObjectPtr< UVisualization > > Active;

	// Collection of visualizations that are settling down
	UPROPERTY( )
	TArray< TObjectPtr< UVisualization > > Settling;

	// Specialized tick to run as part of the VisManager tick
	// Returns true if this queue has more work to do
	friend class UVisManager;
	bool VisTick( float fDeltaT ) const;

	friend class UActionVisBase;
	// Callback to respond to state changes of the child visualizations
	void UpdateVisualizationState( UActionVisBase *Vis );

	// A single family of toggles that should maintain behavior across multiple visualizations
	struct FToggleRefCount
	{
		// The toggle that is being used to control the behavior
		TObjectPtr< UVisToggle > ControlToggle;

		// The other toggles that are requesting the same behavior
		TArray< TObjectPtr< UVisToggle > > Refs;

		// Check if two ref counts are the same
		bool operator==( const FToggleRefCount &Other ) const
		{
			return ControlToggle == Other.ControlToggle;
		}
	};

	// The active toggles across all active & settling visualizations in this queue
	TMultiMap< TObjectPtr< UClass >, FToggleRefCount > ToggleCounts;

	// Increment ref counts or start toggle behaviors
	void EngageToggles( UActionVisBase *Visualization, const TArray< TObjectPtr< UVisToggle > > &Toggles );

	// Decrement ref counts and maybe stop toggle behaviors
	void DisengageToggles( UActionVisBase *Visualization );
};
