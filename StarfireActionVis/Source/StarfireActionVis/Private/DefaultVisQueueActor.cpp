
#include "DefaultVisQueueActor.h"

#include "ActionVis/VisQueueComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DefaultVisQueueActor)

ADefaultVisQueueActor::ADefaultVisQueueActor( )
{
	RootComponent = CreateDefaultSubobject< USceneComponent >( FName( "Root" ) );

	CreateDefaultSubobject< UVisQueueComponent >( FName("VisQueue") );
}