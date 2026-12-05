
#pragma once

#include "GameFramework/Actor.h"

#include "DefaultVisQueueActor.generated.h"

// A default class that can be spawned with a VisQueue if the game doesn't have a class it wants to spawn with one
UCLASS( NotBlueprintable, NotPlaceable )
class ADefaultVisQueueActor : public AActor
{
	GENERATED_BODY( )
public:
	ADefaultVisQueueActor( );
};