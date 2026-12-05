
#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"

#include "ActionVisKismetLibrary.generated.h"

class UActionVisBase;
class UVisualization;
class UVisTask;
class UVisToggle;

// Functions to support custom blueprint nodes
UCLASS( )
class UActionVisKismetLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY( )
public:
	DECLARE_DYNAMIC_DELEGATE_OneParam( FOnVisFinished, UActionVisBase*, Vis );
	DECLARE_DYNAMIC_DELEGATE_OneParam( FOnVisError, FString, ErrorMessage );

	// Factory function for creating a new Visualization
	UFUNCTION( BlueprintCallable, meta = (WorldContext = "WorldContext", DeterminesOutputType = "VisType", BlueprintInternalUseOnly = true) )
	static UVisualization* CreateVisualization( const UObject *WorldContext, TSubclassOf< UVisualization > VisType, FOnVisFinished OnFinished, FOnVisFinished OnSettle, FOnVisError OnError );

	// Activation function for new Visualizations
	UFUNCTION( BlueprintCallable, meta = (BlueprintInternalUseOnly = true) )
	static void QueueVisualization( UVisualization *Visualization );
	
	// Factory function for creating a new Vis Task
	UFUNCTION( BlueprintCallable, meta = (WorldContext = "WorldContext", DeterminesOutputType = "VisType", BlueprintInternalUseOnly = true) )
	static UVisTask* CreateVisTask( UObject *WorldContext, TSubclassOf< UVisTask > VisType, FOnVisFinished OnFinished, FOnVisFinished OnSettle, FOnVisError OnError );

	// Activation function for new Vis Tasks
	UFUNCTION( BlueprintCallable, meta = (BlueprintInternalUseOnly = true) )
	static void ExecuteVisTask( UVisTask *VisTask );

	// Factory function for creating a new Vis Toggle
	UFUNCTION( BlueprintCallable, meta = (WorldContext = "WorldContext", DeterminesOutputType = "ToggleType", BlueprintInternalUseOnly = true))
	static UVisToggle* CreateToggle( UObject *WorldContext, TSubclassOf< UVisToggle > ToggleType );

	// Activation function for new Vis Toggles
	UFUNCTION( BlueprintCallable, meta = (BlueprintInternalUseOnly = true) )
	static void StartToggle( UVisToggle *VisToggle );
};