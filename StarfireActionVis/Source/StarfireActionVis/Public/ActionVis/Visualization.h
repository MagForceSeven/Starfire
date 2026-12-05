
#pragma once

#include "../Private/ActionVisBase.h"

#include "NativeGameplayTags_SF.h"

#include "Visualization.generated.h"

// Master controller for a single sequence of game visualization
UCLASS( Abstract, Blueprintable )
class STARFIREACTIONVIS_API UVisualization : public UActionVisBase
{
	GENERATED_BODY( )
public:
	UE_DECLARE_GAMEPLAY_TAG_SCOPED( DefaultPriority );

	// Configurable priority for sorting visualizations against each other for playback
	UPROPERTY( EditDefaultsOnly, meta = (Categories = "Vis.Priority"))
	FGameplayTag VisPriority = DefaultPriority;

	// Predicate used for insertion sorts of new visualizations
	static bool HeapPredicate( const UVisualization &A, const UVisualization &B )
	{
		return A.Priority < B.Priority;
	}

	// Default/empty implementation for compatibility with VisManager template requirements
	// Intended to be hidden in derived classes with the same name and unique parameters
	// ReSharper disable once CppMemberFunctionMayBeStatic
	void OnCreate( void ) { }

protected:
	friend class UVisManager;

	// Cached priority that is easily sortable
	int Priority;
};