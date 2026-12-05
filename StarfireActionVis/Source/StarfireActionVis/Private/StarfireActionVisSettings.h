
#pragma once

#include "Engine/DeveloperSettings.h"

#include "GameplayTagContainer.h"

#include "StarfireActionVisSettings.generated.h"

// Configuration settings for project specific Action Vis
UCLASS( Config = "Game", DefaultConfig )
class UStarfireActionVisSettings : public UDeveloperSettings
{
	GENERATED_BODY( )
public:
	// The order of priority tags that should be used to sort visualizations for playback
	// Lower indexes are played before higher indexes
	UPROPERTY( EditDefaultsOnly, Config, meta = (Categories = "Vis.Priority") )
	TArray< FGameplayTag > TagPriorities;
	
	// The type of Actor to spawn that provides the default vis queue
	UPROPERTY( EditDefaultsOnly, Config )
	TSoftClassPtr< AActor > DefaultVisQueueActorClass;

	// Developer Settings API
	FName GetContainerName( ) const override;
	FName GetCategoryName( ) const override;
	FName GetSectionName( ) const override;

#if WITH_EDITOR
	FText GetSectionText( ) const override;
	FText GetSectionDescription( ) const override;
#endif
};