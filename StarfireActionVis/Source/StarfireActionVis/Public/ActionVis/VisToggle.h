
#pragma once

#include "UObject/Object.h"

#include "VisToggle.generated.h"

// A simple vis operation that runs at the start and end of a Visualization
UCLASS( Abstract, Blueprintable, DefaultToInstanced, EditInlineNew, CollapseCategories )
class STARFIREACTIONVIS_API UVisToggle : public UObject
{
	GENERATED_BODY( )
public:

#if WITH_EDITOR
	// UObject API
	[[nodiscard]] bool ImplementsGetWorld( ) const override { return true; }

	// Get the set of events that should automatically be present on EventGraphs of new blueprint instances
	[[nodiscard]] static TArray< FName > GetDefaultEventNames( );
#endif

protected:
	friend class UVisQueueComponent;

	// Default behavior ends the toggle on visualization end, but it may be better to end on settle
	// (toggle will still not end until the last toggle is no longer relevant)
	UPROPERTY( EditDefaultsOnly )
	bool bEndOnSettle = false;

	// Hook for derived type to handle first use of the toggle
	UFUNCTION( BlueprintNativeEvent )
	void OnStart( );
	virtual void OnStart_Implementation( );

	// Hook for derived type to handle the last use of the toggle
	UFUNCTION( BlueprintNativeEvent )
	void OnFinished( );
	virtual void OnFinished_Implementation( );

	// Check if two toggles are the same and should be ref-counted together
	UFUNCTION( BlueprintNativeEvent )
	bool IsSameToggle( const UVisToggle *Other ) const;
	virtual bool IsSameToggle_Implementation( const UVisToggle *Other ) const;
};