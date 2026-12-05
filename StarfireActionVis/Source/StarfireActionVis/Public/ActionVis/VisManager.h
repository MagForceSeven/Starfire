
#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "Templates/SubsystemNativeAccessors.h"

#include "NativeGameplayTags_SF.h"
#include "Templates/TypeUtilitiesSF.h"

#include "VisManager.generated.h"

DECLARE_STATS_GROUP( TEXT( "VisManager" ), STATGROUP_ActionVis, STATCAT_Advanced );

class UVisQueueComponent;
class UVisualization;

template < class type_t >
concept CVisualizationType = SFstd::derived_from< type_t, UVisualization >;

// Concept for checking that there's a version of an OnCreate function that can be called for the given var-arg types/order
template < class type_t, class ... args_t >
concept CVisOnCreateArgsMatch = requires( type_t *S, args_t && ... args )
{
	S->OnCreate( std::forward< args_t >( args ) ... );
};

// Top level coordinator of all Visualization Queues
// Main entry point for all visualization logic
UCLASS( BlueprintType )
class STARFIREACTIONVIS_API UVisManager final : public UTickableWorldSubsystem, public TSubsystemNativeAccessors< UVisManager >
{
	GENERATED_BODY( )
public:
	UE_DECLARE_GAMEPLAY_TAG_SCOPED( PrioritiesRootTag );

	// Check if the VisManager is running any visualizations that should block further gameplay
	UFUNCTION( BlueprintCallable )
	[[nodiscard]] bool IsBusy( ) const;

	// Check if the VisManager is running any visualizations
	UFUNCTION( BlueprintCallable )
	[[nodiscard]] bool IsRunning( ) const;

	// Check if the VisManager is doing nothing
	UFUNCTION( BlueprintCallable )
	[[nodiscard]] bool IsIdle( ) const;

	// Halt new visualization activation
	UFUNCTION( BlueprintCallable, meta = (WorldContext = "WorldContext") )
	void PauseVisualizations( const UObject *WorldContext );
	
	// Resume a paused visualization
	UFUNCTION( BlueprintCallable, meta = (WorldContext = "WorldContext") )
	void ResumeVisualizations( const UObject *WorldContext );

	// Create & configure a new visualization for playback
	template < CVisualizationType type_t, class ... args_t >
		requires CVisOnCreateArgsMatch< type_t, args_t ... >
	type_t* CreateVisualization( args_t && ... args ) const;
	template < CVisualizationType type_t, class ... args_t >
		requires CVisOnCreateArgsMatch< type_t, args_t ... >
	type_t* CreateVisualization( const TSubclassOf< type_t > &VisType, args_t && ... args ) const;
	template < CVisualizationType type_t, class ... args_t >
		requires CVisOnCreateArgsMatch< type_t, args_t ... >
	type_t* CreateVisualization( const UClass *VisType, args_t && ... args ) const;

	UVisualization* CreateVisualization( const TSubclassOf< UVisualization > &VisType ) const;

	// Add an existing visualization to the playback queue
	void QueueVisualization( UVisualization *Visualization );

	// Create, configure and queue a new visualization for playback
	// The new visualization will not start until the next Tick,
	//		so further configuration is possible before it executes if desired
	template < CVisualizationType type_t, class ... args_t >
		requires CVisOnCreateArgsMatch< type_t, args_t ... >
	type_t* StartVisualization( args_t && ... args );
	template < CVisualizationType type_t, class ... args_t >
		requires CVisOnCreateArgsMatch< type_t, args_t ... >
	type_t* StartVisualization( const TSubclassOf< type_t > &VisType, args_t && ... args );
	template < CVisualizationType type_t, class ... args_t >
		requires CVisOnCreateArgsMatch< type_t, args_t ... >
	type_t* StartVisualization( const UClass *VisType, args_t && ... args );

	UVisualization* StartVisualization( const TSubclassOf< UVisualization > &VisType );

	// Tickable Game Object API
	void Tick( float DeltaTime ) override;
	bool IsTickable( ) const override;
	bool IsTickableWhenPaused( ) const override { return false; }
	UWorld* GetTickableGameObjectWorld( ) const override { return Super::GetWorld( ); }
	TStatId GetStatId( ) const override { RETURN_QUICK_DECLARE_CYCLE_STAT( UVisManager, STATGROUP_ActionVis ); }

	// World Subsystem API
	void OnWorldBeginPlay( UWorld &InWorld ) override;
protected:
	bool DoesSupportWorldType( EWorldType::Type WorldType ) const override { return (WorldType == EWorldType::Game) || (WorldType == EWorldType::PIE); }

private:
	friend class UGameVisKismetLibrary;
	friend struct FVisManagerExecs;

	// Internal utility for creating a visualization
	UVisualization* CreateVisualization_Internal( const UClass *VisType ) const;

	// Accessor to a queue (future extension point if there is need for more than one queue)
	[[nodiscard]] UVisQueueComponent* GetVisQueue( ) const;
	
	// Utility for spawning a default queue if one is not provided or is in error
	void SpawnDefaultVisActor( UWorld &InWorld );

	// Update state for a change in queue visualization state
	void HandleQueueStateChange( UVisQueueComponent *VisQueue );

	// Collection of world contexts that have paused the visualization playback
	UPROPERTY( )
	TSet< TObjectPtr< const UObject > > PauseContexts;

	// The component that is the default vis queue
	UPROPERTY( )
	TObjectPtr< UVisQueueComponent > DefaultVisQueue;

	// The vis queues that are currently running visualizations
	UPROPERTY( )
	TArray< TObjectPtr< UVisQueueComponent > > ActiveQueues;
};

#if CPP
#define VIS_MANAGER_HPP
#include "../../Private/VisManager.hpp"
#undef VIS_MANAGER_HPP
#endif