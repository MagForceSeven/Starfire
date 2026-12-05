
#include "StarfireActionVisSettings.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(StarfireActionVisSettings)

#define LOCTEXT_NAMESPACE "StarfireActionVis_DeveloperSettings"

FName UStarfireActionVisSettings::GetContainerName( ) const
{
	return FName( "Project" );
}

FName UStarfireActionVisSettings::GetCategoryName( ) const
{
	return FName( "Game" );
}

FName UStarfireActionVisSettings::GetSectionName( ) const
{
	return FName( "Starfire Action Vis Settings" );
}

#if WITH_EDITOR
FText UStarfireActionVisSettings::GetSectionText( ) const
{
	return LOCTEXT( "SectionText", "Starfire Action Vis Settings" );
}

FText UStarfireActionVisSettings::GetSectionDescription( ) const
{
	return LOCTEXT( "SectionDescription", "Configuration options for the Starfire Action Vis plugin" );
}
#endif

#undef LOCTEXT_NAMESPACE