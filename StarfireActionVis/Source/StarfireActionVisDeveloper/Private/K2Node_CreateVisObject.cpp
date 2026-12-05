
#include "K2Node_CreateVisObject.h"

// Starfire Utilities
#include "StarfireK2Utilities.h"

// Slate
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"

// Blueprint Graph
#include "BlueprintEditorSettings.h"

// Kismet Compiler
#include "KismetCompiler.h"

// Unreal Ed
#include "SourceCodeNavigation.h"
#include "UnrealEdGlobals.h"
#include "Editor/UnrealEdEngine.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(K2Node_CreateVisObject)

#define LOCTEXT_NAMESPACE "K2Node_ExecuteVisualization"

void UK2Node_CreateVisObject::CreatePinsForClass( UClass *InClass, TArray< UEdGraphPin* > *OutClassPins )
{
	Super::CreatePinsForClass( InClass, OutClassPins );

	// Update any AActor inputs to be reference params since they are never asset options
	// Removes the dropdown which, for these inputs, is useless
	for (const auto Pin : Pins)
	{
		if (!IsSpawnVarPin( Pin ))
			continue;

		if (Pin->Direction != EGPD_Input)
			continue;

		if (Pin->PinType.ContainerType != EPinContainerType::None)
			continue;

		if (Pin->PinType.PinCategory != UEdGraphSchema_K2::PC_Object)
			continue;

		const auto PinClassType = Cast< UClass >( Pin->PinType.PinSubCategoryObject );
		if (PinClassType == nullptr)
			continue;

		if (!PinClassType->IsChildOf< AActor >( ))
			continue;

		Pin->PinType.bIsConst = true;
		Pin->PinType.bIsReference = true;
	}
}

bool UK2Node_CreateVisObject::CanJumpToDefinition( ) const
{
	return GetClassToSpawn( ) != nullptr;
}

void UK2Node_CreateVisObject::JumpToDefinition( ) const
{
	const auto TargetType = GetClassToSpawn( );
	const auto BlueprintSettings = GetDefault< UBlueprintEditorSettings >( );
	const auto bNavigateToNative = BlueprintSettings->bNavigateToNativeFunctionsFromCallNodes;

	if (TargetType->IsInBlueprint( ))
	{
		GUnrealEd->GetEditorSubsystem< UAssetEditorSubsystem >( )->OpenEditorForAsset( TargetType->ClassGeneratedBy );
		return;
	}

	if (!bNavigateToNative)
	{
		FNotificationInfo Info( LOCTEXT("NavigateToNativeDisabled", "Navigation to Native (c++) Functions Disabled") );
		Info.ExpireDuration = 10.0f;
		Info.CheckBoxState = bNavigateToNative ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
		Info.CheckBoxStateChanged = FOnCheckStateChanged::CreateStatic( [ ]( ECheckBoxState NewState ) -> void
		{
			const FScopedTransaction Transaction( LOCTEXT("ChangeNavigateToNativeFunctionsFromCallNodes", "Change Navigate to Native Functions from Call Nodes Setting") );
			UBlueprintEditorSettings* Settings = GetMutableDefault< UBlueprintEditorSettings >( );
			Settings->Modify( );
			Settings->bNavigateToNativeFunctionsFromCallNodes = (NewState == ECheckBoxState::Checked);
			Settings->SaveConfig( );
		});
		FSlateNotificationManager::Get( ).AddNotification( Info );
		return;
	}

	if (FSourceCodeNavigation::CanNavigateToClass( TargetType ))
		FSourceCodeNavigation::NavigateToClass( TargetType );

	Super::JumpToDefinition( );
}

FString UK2Node_CreateVisObject::GetPinMetaData( FName InPinName, FName InKey )
{
	auto MetaData = Super::GetPinMetaData( InPinName, InKey );
	if (!MetaData.IsEmpty( ))
		return MetaData;

	const auto Class = GetClassToSpawn( );
	if (Class == nullptr)
		return { };

	const auto Property = Class->FindPropertyByName( InPinName );
	if (Property == nullptr)
		return { };

	const auto PropertyMeta = Property->FindMetaData( *InKey.ToString( ) );
	if (PropertyMeta != nullptr)
		return *PropertyMeta;

	return { };
}

FText UK2Node_CreateVisObject::GetMenuCategory( ) const
{
	return LOCTEXT( "MenuCategory", "Game Vis" );
}

FSlateIcon UK2Node_CreateVisObject::GetIconAndTint( FLinearColor &OutColor ) const
{
	return StarfireK2Utilities::GetFunctionIconAndTint( OutColor );
}

FText UK2Node_CreateVisObject::GetDefaultNodeTitle( ) const
{
	return GetBaseNodeTitle( );
}

bool UK2Node_CreateVisObject::CheckForErrors( const FKismetCompilerContext &CompilerContext ) const
{
	bool bError = false;

	// Treat non-advanced pins as required inputs
    for (const auto Pin : Pins)
    {
    	if (!IsSpawnVarPin( Pin ))
    		continue;

    	if (Pin->Direction != EGPD_Input)
    		continue;

    	if (Pin->bAdvancedView)
    		continue;

    	if (!Pin->LinkedTo.IsEmpty( ))
    		continue;

    	if (Pin->PinType.PinCategory == UEdGraphSchema_K2::PC_Object)
    	{
    		if (Pin->DefaultObject != nullptr)
    			continue;
    	}
    	else if (Pin->PinType.PinCategory == UEdGraphSchema_K2::PC_Text)
    	{
    		if (!Pin->DefaultTextValue.IsEmpty( ))
    			continue;
    	}
    	else
    	{
    		if (!Pin->DefaultValue.IsEmpty( ))
    			continue;
    	}

    	CompilerContext.MessageLog.Error( *FText::Format( LOCTEXT("RequiredParam_Error", "Vis node @@ is missing input for required spawn parameter {0}." ), FText::FromName( Pin->PinName ) ).ToString( ), this );
    	bError = true;
    }

	return bError;
}

#undef LOCTEXT_NAMESPACE
