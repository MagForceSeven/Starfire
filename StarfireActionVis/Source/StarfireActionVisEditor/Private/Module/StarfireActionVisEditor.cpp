
#include "StarfireActionVisEditor.h"

#include "ActionVisBase.h"
#include "ActionVis/VisToggle.h"

// Starfire Utilities
#include "DefaultEventsManager.h"

#define LOCTEXT_NAMESPACE "StarfireActionVisEditor"

void FStarfireActionVisEditor::StartupModule( )
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
	UDefaultEventsManager::UpdateClasses.Push( { UActionVisBase::StaticClass( ), UActionVisBase::GetDefaultEventNames( ) } );
	UDefaultEventsManager::UpdateClasses.Push( { UVisToggle::StaticClass( ), UVisToggle::GetDefaultEventNames( ) } );
}

void FStarfireActionVisEditor::ShutdownModule( )
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE( FStarfireActionVisEditor, StarfireActionVisEditor )