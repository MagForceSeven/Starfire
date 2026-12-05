
#pragma once

#include "UObject/Object.h"

#include "ActionVisBase.generated.h"

class UVisTask;
class UVisToggle;
class UVisQueueComponent;

// Base class for functionality common to Visualizations & VisTasks
UCLASS( Abstract, NotBlueprintable )
class STARFIREACTIONVIS_API UActionVisBase : public UObject
{
	GENERATED_BODY( )
public:
	// Check if this instance is currently waiting to start
	[[nodiscard]] bool IsPending( ) const { return (State == EVisState::Pending); }
	// Check if this instance is actively visualizing
	[[nodiscard]] bool IsExecuting( ) const { return (State == EVisState::Executing) || (State == EVisState::Settling); }
	// Check if this instance is within the settling window
	[[nodiscard]] bool IsSettling( ) const { return (State == EVisState::Settling); }
	// Check if this instance has completed visualizing
	[[nodiscard]] bool IsFinished() const { return (State == EVisState::Finished) || (State == EVisState::Error); }
	// Check if this instance has resulted in an execution error
	[[nodiscard]] bool HasErrored( ) const { return (State == EVisState::Error); }

	// Retrieve the description for whatever error might have caused this visualization to fail during execution
	[[nodiscard]] FString GetErrorDescription( void ) const { return ErrorDescription; }

#if WITH_EDITOR
	// Get the set of events that should automatically be present on EventGraphs of new blueprint instances
	[[nodiscard]] static TArray< FName > GetDefaultEventNames( );
#endif

	// Object API
	[[nodiscard]] UWorld* GetWorld( ) const override;
#if WITH_EDITOR
	EDataValidationResult IsDataValid( FDataValidationContext& Context ) const override;
#endif

	// Callback for state changes of the visualization
	DECLARE_MULTICAST_DELEGATE_OneParam( FVisStateChange, UActionVisBase* );
	FVisStateChange OnVisStateChange;

	// Functions for child classes to update the VisBase state machine
protected:
	// Start the process of settling for this visualization
	UFUNCTION( BlueprintCallable, Category = "Visualization" )
	void SettleVisualization( );

	void SettleVisualization( bool bSkipStateBroadcast );

	// Start the process of finishing for this visualization
	// FinishVisualization_BP is the blueprint callable version of this function
	void FinishVisualization( bool bSkipStateBroadcast = false );

	// Finish this visualization but indicate that something has gone wrong
	UFUNCTION( BlueprintCallable, Category = "Visualization" )
	void FinishWithError( const FString &Error );
	
	// State machine hooks for derived types.
	// Child classes are not expected to call Super:: in their implementations

	// Hook for derived type to handle the initial creation of the visualization
	UFUNCTION( BlueprintNativeEvent )
	void OnInitialize( );
	virtual void OnInitialize_Implementation( );

	// Hook for derived type to handle the start of the visualization sequence
	UFUNCTION( BlueprintNativeEvent )
	void OnStart( );
	virtual void OnStart_Implementation( );

	// Hook for derived type to handle per-frame ticking of the visualization sequence (not recommended, but supported)
	UFUNCTION( BlueprintNativeEvent )
	void OnTick( float fDeltaT );
	virtual void OnTick_Implementation( float fDeltaT );

	// Hook for derived type to handle the initiation of the settling process
	UFUNCTION( BlueprintNativeEvent )
	void OnSettle( );
	virtual void OnSettle_Implementation( );

	// Hook for derived type to handle the finishing of the visualization
	UFUNCTION( BlueprintNativeEvent )
	void OnFinished( );
	virtual void OnFinished_Implementation( );

private:
	friend class UVisManager;
	friend class UVisQueueComponent;
	friend class UActionVisKismetLibrary;
	friend struct FVisManagerExecs;

	// Trigger post construction setup
	void Initialize( );
	
	// Trigger for this instance to start its process of visualization
	void Start( );
	
	// Trigger for this instance to execute per-frame processing
	void Tick( float fDeltaT );

	// Utility to add a task as a child of this visualization
	void AddTask( UVisTask *NewTask );
	
	// Check if all the tasks have been marked as completing execution
	[[nodiscard]] bool AreTasksFinished( ) const;

	// Utility to add toggles requested at runtime during this visualization
	void AddToggle( UVisToggle* NewToggle );
	
	// The possible states of a visualization
	enum class EVisState
	{
		Pending,
		Executing,
		Settling,
		Finished,
		Error
	};

	// The current state of this visualization
	EVisState State = EVisState::Pending;

	// Flag identifying that the start process has completed to resolve logic during instantaneous visualizations (finishes in the same frame as starting)
	bool bFinishedStarting = false;

	// The error that may have occurred that caused this visualization to terminate
	FString ErrorDescription;

	// The sub-visualizations begun by this visualization
	UPROPERTY( VisibleInstanceOnly, Instanced )
	TArray< TObjectPtr< UVisTask > > Tasks;

	// The toggles that should be enabled for the duration of this visualization
	UPROPERTY( EditDefaultsOnly, Instanced )
	TArray< TObjectPtr< UVisToggle > > Toggles;

	// Get the queue that this visualization is a part of
	[[nodiscard]] UVisQueueComponent* GetQueueComponent( ) const;

	// Complete the visualization (possibly waiting for any sub-visualizations to complete)
	UFUNCTION( BlueprintCallable, Category = "Visualization", meta = (Latent, LatentInfo = "ActionInfo", DisplayName = "Finish Visualization") )
	void FinishVisualization_BP( FLatentActionInfo ActionInfo, bool WaitOnTaskCompletions = true );
};