
#include "ActionVis/VisToggle.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(VisToggle)

void UVisToggle::OnStart_Implementation( )
{
	// Nothing to do
}

void UVisToggle::OnFinished_Implementation( )
{
	// Nothing to do
}

bool UVisToggle::IsSameToggle_Implementation( const UVisToggle *Other ) const
{
	return true;
}

#if WITH_EDITOR
TArray< FName > UVisToggle::GetDefaultEventNames( )
{
	const TArray< FName > EventNames =
	{
		GET_FUNCTION_NAME_CHECKED( UVisToggle, OnStart ),
		GET_FUNCTION_NAME_CHECKED( UVisToggle, OnFinished ),
	};

	return EventNames;
}
#endif
