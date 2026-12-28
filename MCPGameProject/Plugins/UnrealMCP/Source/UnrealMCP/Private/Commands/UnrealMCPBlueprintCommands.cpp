#include "Commands/UnrealMCPBlueprintCommands.h"
#include "Commands/UnrealMCPCommonUtils.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Factories/BlueprintFactory.h"
#include "Factories/StructureFactory.h"
#include "Engine/UserDefinedStruct.h"
#include "Kismet2/StructureEditorUtils.h"
#include "UserDefinedStructure/UserDefinedStructEditorData.h"
#include "EdGraphSchema_K2.h"
#include "K2Node_Event.h"
#include "K2Node_VariableGet.h"
#include "K2Node_VariableSet.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Kismet2/CompilerResultsLog.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/SCS_Node.h"
#include "UObject/Field.h"
#include "UObject/FieldPath.h"
#include "EditorAssetLibrary.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Engine/DataTable.h"
#include "JsonObjectConverter.h"
#include "UObject/UnrealType.h"
#include "UObject/SavePackage.h"

FUnrealMCPBlueprintCommands::FUnrealMCPBlueprintCommands()
{
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintCommands::HandleCommand(const FString& CommandType, const TSharedPtr<FJsonObject>& Params)
{
    if (CommandType == TEXT("create_blueprint"))
    {
        return HandleCreateBlueprint(Params);
    }
    else if (CommandType == TEXT("add_component_to_blueprint"))
    {
        return HandleAddComponentToBlueprint(Params);
    }
    else if (CommandType == TEXT("set_component_property"))
    {
        return HandleSetComponentProperty(Params);
    }
    else if (CommandType == TEXT("set_physics_properties"))
    {
        return HandleSetPhysicsProperties(Params);
    }
    else if (CommandType == TEXT("compile_blueprint"))
    {
        return HandleCompileBlueprint(Params);
    }
    else if (CommandType == TEXT("set_blueprint_property"))
    {
        return HandleSetBlueprintProperty(Params);
    }
    else if (CommandType == TEXT("set_static_mesh_properties"))
    {
        return HandleSetStaticMeshProperties(Params);
    }
    else if (CommandType == TEXT("set_pawn_properties"))
    {
        return HandleSetPawnProperties(Params);
    }
    else if (CommandType == TEXT("create_user_defined_struct"))
    {
        return HandleCreateUserDefinedStruct(Params);
    }
    else if (CommandType == TEXT("add_struct_variable"))
    {
        return HandleAddStructVariable(Params);
    }
    else if (CommandType == TEXT("get_data_table_row"))
    {
        return HandleGetDataTableRow(Params);
    }
    else if (CommandType == TEXT("set_data_table_row"))
    {
        return HandleSetDataTableRow(Params);
    }
    else if (CommandType == TEXT("add_data_table_row"))
    {
        return HandleAddDataTableRow(Params);
    }
    else if (CommandType == TEXT("rename_data_table_row"))
    {
        return HandleRenameDataTableRow(Params);
    }
    else if (CommandType == TEXT("remove_data_table_row"))
    {
        return HandleRemoveDataTableRow(Params);
    }

    return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Unknown blueprint command: %s"), *CommandType));
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintCommands::HandleCreateBlueprint(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'name' parameter"));
    }

    // Check if blueprint already exists
    FString PackagePath = TEXT("/Game/Blueprints/");
    FString AssetName = BlueprintName;
    if (UEditorAssetLibrary::DoesAssetExist(PackagePath + AssetName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint already exists: %s"), *BlueprintName));
    }

    // Create the blueprint factory
    UBlueprintFactory* Factory = NewObject<UBlueprintFactory>();
    
    // Handle parent class
    FString ParentClass;
    Params->TryGetStringField(TEXT("parent_class"), ParentClass);
    
    // Default to Actor if no parent class specified
    UClass* SelectedParentClass = AActor::StaticClass();
    
    // Try to find the specified parent class
    if (!ParentClass.IsEmpty())
    {
        FString ClassName = ParentClass;
        if (!ClassName.StartsWith(TEXT("A")))
        {
            ClassName = TEXT("A") + ClassName;
        }
        
        // First try direct StaticClass lookup for common classes
        UClass* FoundClass = nullptr;
        if (ClassName == TEXT("APawn"))
        {
            FoundClass = APawn::StaticClass();
        }
        else if (ClassName == TEXT("AActor"))
        {
            FoundClass = AActor::StaticClass();
        }
        else
        {
            // Try loading the class using LoadClass which is more reliable than FindObject
            const FString ClassPath = FString::Printf(TEXT("/Script/Engine.%s"), *ClassName);
            FoundClass = LoadClass<AActor>(nullptr, *ClassPath);
            
            if (!FoundClass)
            {
                // Try alternate paths if not found
                const FString GameClassPath = FString::Printf(TEXT("/Script/Game.%s"), *ClassName);
                FoundClass = LoadClass<AActor>(nullptr, *GameClassPath);
            }
        }

        if (FoundClass)
        {
            SelectedParentClass = FoundClass;
            UE_LOG(LogTemp, Log, TEXT("Successfully set parent class to '%s'"), *ClassName);
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("Could not find specified parent class '%s' at paths: /Script/Engine.%s or /Script/Game.%s, defaulting to AActor"), 
                *ClassName, *ClassName, *ClassName);
        }
    }
    
    Factory->ParentClass = SelectedParentClass;

    // Create the blueprint
    UPackage* Package = CreatePackage(*(PackagePath + AssetName));
    UBlueprint* NewBlueprint = Cast<UBlueprint>(Factory->FactoryCreateNew(UBlueprint::StaticClass(), Package, *AssetName, RF_Standalone | RF_Public, nullptr, GWarn));

    if (NewBlueprint)
    {
        // Notify the asset registry
        FAssetRegistryModule::AssetCreated(NewBlueprint);

        // Mark the package dirty
        Package->MarkPackageDirty();

        TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
        ResultObj->SetStringField(TEXT("name"), AssetName);
        ResultObj->SetStringField(TEXT("path"), PackagePath + AssetName);
        return ResultObj;
    }

    return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create blueprint"));
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintCommands::HandleAddComponentToBlueprint(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString ComponentType;
    if (!Params->TryGetStringField(TEXT("component_type"), ComponentType))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'type' parameter"));
    }

    FString ComponentName;
    if (!Params->TryGetStringField(TEXT("component_name"), ComponentName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'name' parameter"));
    }

    // Find the blueprint
    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    // Create the component - dynamically find the component class by name
    UClass* ComponentClass = nullptr;

    // Try to find the class with exact name first
    ComponentClass = FindObject<UClass>(ANY_PACKAGE, *ComponentType);
    
    // If not found, try with "Component" suffix
    if (!ComponentClass && !ComponentType.EndsWith(TEXT("Component")))
    {
        FString ComponentTypeWithSuffix = ComponentType + TEXT("Component");
        ComponentClass = FindObject<UClass>(ANY_PACKAGE, *ComponentTypeWithSuffix);
    }
    
    // If still not found, try with "U" prefix
    if (!ComponentClass && !ComponentType.StartsWith(TEXT("U")))
    {
        FString ComponentTypeWithPrefix = TEXT("U") + ComponentType;
        ComponentClass = FindObject<UClass>(ANY_PACKAGE, *ComponentTypeWithPrefix);
        
        // Try with both prefix and suffix
        if (!ComponentClass && !ComponentType.EndsWith(TEXT("Component")))
        {
            FString ComponentTypeWithBoth = TEXT("U") + ComponentType + TEXT("Component");
            ComponentClass = FindObject<UClass>(ANY_PACKAGE, *ComponentTypeWithBoth);
        }
    }
    
    // Verify that the class is a valid component type
    if (!ComponentClass || !ComponentClass->IsChildOf(UActorComponent::StaticClass()))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Unknown component type: %s"), *ComponentType));
    }

    // Add the component to the blueprint
    USCS_Node* NewNode = Blueprint->SimpleConstructionScript->CreateNode(ComponentClass, *ComponentName);
    if (NewNode)
    {
        // Set transform if provided
        USceneComponent* SceneComponent = Cast<USceneComponent>(NewNode->ComponentTemplate);
        if (SceneComponent)
        {
            if (Params->HasField(TEXT("location")))
            {
                SceneComponent->SetRelativeLocation(FUnrealMCPCommonUtils::GetVectorFromJson(Params, TEXT("location")));
            }
            if (Params->HasField(TEXT("rotation")))
            {
                SceneComponent->SetRelativeRotation(FUnrealMCPCommonUtils::GetRotatorFromJson(Params, TEXT("rotation")));
            }
            if (Params->HasField(TEXT("scale")))
            {
                SceneComponent->SetRelativeScale3D(FUnrealMCPCommonUtils::GetVectorFromJson(Params, TEXT("scale")));
            }
        }

        // Add to root if no parent specified
        Blueprint->SimpleConstructionScript->AddNode(NewNode);

        // Compile the blueprint
        FKismetEditorUtilities::CompileBlueprint(Blueprint);

        TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
        ResultObj->SetStringField(TEXT("component_name"), ComponentName);
        ResultObj->SetStringField(TEXT("component_type"), ComponentType);
        return ResultObj;
    }

    return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to add component to blueprint"));
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintCommands::HandleSetComponentProperty(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString ComponentName;
    if (!Params->TryGetStringField(TEXT("component_name"), ComponentName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'component_name' parameter"));
    }

    FString PropertyName;
    if (!Params->TryGetStringField(TEXT("property_name"), PropertyName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'property_name' parameter"));
    }

    // Log all input parameters for debugging
    UE_LOG(LogTemp, Warning, TEXT("SetComponentProperty - Blueprint: %s, Component: %s, Property: %s"), 
        *BlueprintName, *ComponentName, *PropertyName);
    
    // Log property_value if available
    if (Params->HasField(TEXT("property_value")))
    {
        TSharedPtr<FJsonValue> JsonValue = Params->Values.FindRef(TEXT("property_value"));
        FString ValueType;
        
        switch(JsonValue->Type)
        {
            case EJson::Boolean: ValueType = FString::Printf(TEXT("Boolean: %s"), JsonValue->AsBool() ? TEXT("true") : TEXT("false")); break;
            case EJson::Number: ValueType = FString::Printf(TEXT("Number: %f"), JsonValue->AsNumber()); break;
            case EJson::String: ValueType = FString::Printf(TEXT("String: %s"), *JsonValue->AsString()); break;
            case EJson::Array: ValueType = TEXT("Array"); break;
            case EJson::Object: ValueType = TEXT("Object"); break;
            default: ValueType = TEXT("Unknown"); break;
        }
        
        UE_LOG(LogTemp, Warning, TEXT("SetComponentProperty - Value Type: %s"), *ValueType);
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("SetComponentProperty - No property_value provided"));
    }

    // Find the blueprint
    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - Blueprint not found: %s"), *BlueprintName);
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }
    else
    {
        UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Blueprint found: %s (Class: %s)"), 
            *BlueprintName, 
            Blueprint->GeneratedClass ? *Blueprint->GeneratedClass->GetName() : TEXT("NULL"));
    }

    // Find the component
    USCS_Node* ComponentNode = nullptr;
    UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Searching for component %s in blueprint nodes"), *ComponentName);
    
    if (!Blueprint->SimpleConstructionScript)
    {
        UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - SimpleConstructionScript is NULL for blueprint %s"), *BlueprintName);
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Invalid blueprint construction script"));
    }
    
    for (USCS_Node* Node : Blueprint->SimpleConstructionScript->GetAllNodes())
    {
        if (Node)
        {
            UE_LOG(LogTemp, Verbose, TEXT("SetComponentProperty - Found node: %s"), *Node->GetVariableName().ToString());
            if (Node->GetVariableName().ToString() == ComponentName)
            {
                ComponentNode = Node;
                break;
            }
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("SetComponentProperty - Found NULL node in blueprint"));
        }
    }

    if (!ComponentNode)
    {
        UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - Component not found: %s"), *ComponentName);
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Component not found: %s"), *ComponentName));
    }
    else
    {
        UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Component found: %s (Class: %s)"), 
            *ComponentName, 
            ComponentNode->ComponentTemplate ? *ComponentNode->ComponentTemplate->GetClass()->GetName() : TEXT("NULL"));
    }

    // Get the component template
    UObject* ComponentTemplate = ComponentNode->ComponentTemplate;
    if (!ComponentTemplate)
    {
        UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - Component template is NULL for %s"), *ComponentName);
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Invalid component template"));
    }

    // Check if this is a Spring Arm component and log special debug info
    if (ComponentTemplate->GetClass()->GetName().Contains(TEXT("SpringArm")))
    {
        UE_LOG(LogTemp, Warning, TEXT("SetComponentProperty - SpringArm component detected! Class: %s"), 
            *ComponentTemplate->GetClass()->GetPathName());
            
        // Log all properties of the SpringArm component class
        UE_LOG(LogTemp, Warning, TEXT("SetComponentProperty - SpringArm properties:"));
        for (TFieldIterator<FProperty> PropIt(ComponentTemplate->GetClass()); PropIt; ++PropIt)
        {
            FProperty* Prop = *PropIt;
            UE_LOG(LogTemp, Warning, TEXT("  - %s (%s)"), *Prop->GetName(), *Prop->GetCPPType());
        }

        // Special handling for Spring Arm properties
        if (Params->HasField(TEXT("property_value")))
        {
            TSharedPtr<FJsonValue> JsonValue = Params->Values.FindRef(TEXT("property_value"));
            
            // Get the property using the new FField system
            FProperty* Property = FindFProperty<FProperty>(ComponentTemplate->GetClass(), *PropertyName);
            if (!Property)
            {
                UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - Property %s not found on SpringArm component"), *PropertyName);
                return FUnrealMCPCommonUtils::CreateErrorResponse(
                    FString::Printf(TEXT("Property %s not found on SpringArm component"), *PropertyName));
            }

            // Create a scope guard to ensure property cleanup
            struct FScopeGuard
            {
                UObject* Object;
                FScopeGuard(UObject* InObject) : Object(InObject) 
                {
                    if (Object)
                    {
                        Object->Modify();
                    }
                }
                ~FScopeGuard()
                {
                    if (Object)
                    {
                        Object->PostEditChange();
                    }
                }
            } ScopeGuard(ComponentTemplate);

            bool bSuccess = false;
            FString ErrorMessage;

            // Handle specific Spring Arm property types
            if (FFloatProperty* FloatProp = CastField<FFloatProperty>(Property))
            {
                if (JsonValue->Type == EJson::Number)
                {
                    const float Value = JsonValue->AsNumber();
                    UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Setting float property %s to %f"), *PropertyName, Value);
                    FloatProp->SetPropertyValue_InContainer(ComponentTemplate, Value);
                    bSuccess = true;
                }
            }
            else if (FBoolProperty* BoolProp = CastField<FBoolProperty>(Property))
            {
                if (JsonValue->Type == EJson::Boolean)
                {
                    const bool Value = JsonValue->AsBool();
                    UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Setting bool property %s to %d"), *PropertyName, Value);
                    BoolProp->SetPropertyValue_InContainer(ComponentTemplate, Value);
                    bSuccess = true;
                }
            }
            else if (FStructProperty* StructProp = CastField<FStructProperty>(Property))
            {
                UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Handling struct property %s of type %s"), 
                    *PropertyName, *StructProp->Struct->GetName());
                
                // Special handling for common Spring Arm struct properties
                if (StructProp->Struct == TBaseStructure<FVector>::Get())
                {
                    if (JsonValue->Type == EJson::Array)
                    {
                        const TArray<TSharedPtr<FJsonValue>>& Arr = JsonValue->AsArray();
                        if (Arr.Num() == 3)
                        {
                            FVector Vec(
                                Arr[0]->AsNumber(),
                                Arr[1]->AsNumber(),
                                Arr[2]->AsNumber()
                            );
                            void* PropertyAddr = StructProp->ContainerPtrToValuePtr<void>(ComponentTemplate);
                            StructProp->CopySingleValue(PropertyAddr, &Vec);
                            bSuccess = true;
                        }
                    }
                }
                else if (StructProp->Struct == TBaseStructure<FRotator>::Get())
                {
                    if (JsonValue->Type == EJson::Array)
                    {
                        const TArray<TSharedPtr<FJsonValue>>& Arr = JsonValue->AsArray();
                        if (Arr.Num() == 3)
                        {
                            FRotator Rot(
                                Arr[0]->AsNumber(),
                                Arr[1]->AsNumber(),
                                Arr[2]->AsNumber()
                            );
                            void* PropertyAddr = StructProp->ContainerPtrToValuePtr<void>(ComponentTemplate);
                            StructProp->CopySingleValue(PropertyAddr, &Rot);
                            bSuccess = true;
                        }
                    }
                }
            }

            if (bSuccess)
            {
                // Mark the blueprint as modified
                UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Successfully set SpringArm property %s"), *PropertyName);
                FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

                TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
                ResultObj->SetStringField(TEXT("component"), ComponentName);
                ResultObj->SetStringField(TEXT("property"), PropertyName);
                ResultObj->SetBoolField(TEXT("success"), true);
                return ResultObj;
            }
            else
            {
                UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - Failed to set SpringArm property %s"), *PropertyName);
                return FUnrealMCPCommonUtils::CreateErrorResponse(
                    FString::Printf(TEXT("Failed to set SpringArm property %s"), *PropertyName));
            }
        }
    }

    // Regular property handling for non-Spring Arm components continues...

    // Set the property value
    if (Params->HasField(TEXT("property_value")))
    {
        TSharedPtr<FJsonValue> JsonValue = Params->Values.FindRef(TEXT("property_value"));
        
        // Get the property
        FProperty* Property = FindFProperty<FProperty>(ComponentTemplate->GetClass(), *PropertyName);
        if (!Property)
        {
            UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - Property %s not found on component %s"), 
                *PropertyName, *ComponentName);
            
            // List all available properties for this component
            UE_LOG(LogTemp, Warning, TEXT("SetComponentProperty - Available properties for %s:"), *ComponentName);
            for (TFieldIterator<FProperty> PropIt(ComponentTemplate->GetClass()); PropIt; ++PropIt)
            {
                FProperty* Prop = *PropIt;
                UE_LOG(LogTemp, Warning, TEXT("  - %s (%s)"), *Prop->GetName(), *Prop->GetCPPType());
            }
            
            return FUnrealMCPCommonUtils::CreateErrorResponse(
                FString::Printf(TEXT("Property %s not found on component %s"), *PropertyName, *ComponentName));
        }
        else
        {
            UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Property found: %s (Type: %s)"), 
                *PropertyName, *Property->GetCPPType());
        }

        bool bSuccess = false;
        FString ErrorMessage;

        // Handle different property types
        UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Attempting to set property %s"), *PropertyName);
        
        // Add try-catch block to catch and log any crashes
        try
        {
            if (FStructProperty* StructProp = CastField<FStructProperty>(Property))
            {
                // Handle vector properties
                UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Property is a struct: %s"), 
                    StructProp->Struct ? *StructProp->Struct->GetName() : TEXT("NULL"));
                    
                if (StructProp->Struct == TBaseStructure<FVector>::Get())
                {
                    if (JsonValue->Type == EJson::Array)
                    {
                        // Handle array input [x, y, z]
                        const TArray<TSharedPtr<FJsonValue>>& Arr = JsonValue->AsArray();
                        if (Arr.Num() == 3)
                        {
                            FVector Vec(
                                Arr[0]->AsNumber(),
                                Arr[1]->AsNumber(),
                                Arr[2]->AsNumber()
                            );
                            void* PropertyAddr = StructProp->ContainerPtrToValuePtr<void>(ComponentTemplate);
                            UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Setting Vector(%f, %f, %f)"), 
                                Vec.X, Vec.Y, Vec.Z);
                            StructProp->CopySingleValue(PropertyAddr, &Vec);
                            bSuccess = true;
                        }
                        else
                        {
                            ErrorMessage = FString::Printf(TEXT("Vector property requires 3 values, got %d"), Arr.Num());
                            UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - %s"), *ErrorMessage);
                        }
                    }
                    else if (JsonValue->Type == EJson::Number)
                    {
                        // Handle scalar input (sets all components to same value)
                        float Value = JsonValue->AsNumber();
                        FVector Vec(Value, Value, Value);
                        void* PropertyAddr = StructProp->ContainerPtrToValuePtr<void>(ComponentTemplate);
                        UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Setting Vector(%f, %f, %f) from scalar"), 
                            Vec.X, Vec.Y, Vec.Z);
                        StructProp->CopySingleValue(PropertyAddr, &Vec);
                        bSuccess = true;
                    }
                    else
                    {
                        ErrorMessage = TEXT("Vector property requires either a single number or array of 3 numbers");
                        UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - %s"), *ErrorMessage);
                    }
                }
                else
                {
                    // Handle other struct properties using default handler
                    UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Using generic struct handler for %s"), 
                        *PropertyName);
                    bSuccess = FUnrealMCPCommonUtils::SetObjectProperty(ComponentTemplate, PropertyName, JsonValue, ErrorMessage);
                    if (!bSuccess)
                    {
                        UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - Failed to set struct property: %s"), *ErrorMessage);
                    }
                }
            }
            else if (FEnumProperty* EnumProp = CastField<FEnumProperty>(Property))
            {
                // Handle enum properties
                UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Property is an enum"));
                if (JsonValue->Type == EJson::String)
                {
                    FString EnumValueName = JsonValue->AsString();
                    UEnum* Enum = EnumProp->GetEnum();
                    UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Setting enum from string: %s"), *EnumValueName);
                    
                    if (Enum)
                    {
                        int64 EnumValue = Enum->GetValueByNameString(EnumValueName);
                        
                        if (EnumValue != INDEX_NONE)
                        {
                            UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Found enum value: %lld"), EnumValue);
                            void* PropertyAddr = EnumProp->ContainerPtrToValuePtr<void>(ComponentTemplate);
                            EnumProp->GetUnderlyingProperty()->SetIntPropertyValue(
                                PropertyAddr,
                                EnumValue
                            );
                            bSuccess = true;
                        }
                        else
                        {
                            // List all possible enum values
                            UE_LOG(LogTemp, Warning, TEXT("SetComponentProperty - Available enum values for %s:"), 
                                *Enum->GetName());
                            for (int32 i = 0; i < Enum->NumEnums(); i++)
                            {
                                UE_LOG(LogTemp, Warning, TEXT("  - %s (%lld)"), 
                                    *Enum->GetNameStringByIndex(i),
                                    Enum->GetValueByIndex(i));
                            }
                            
                            ErrorMessage = FString::Printf(TEXT("Invalid enum value '%s' for property %s"), 
                                *EnumValueName, *PropertyName);
                            UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - %s"), *ErrorMessage);
                        }
                    }
                    else
                    {
                        ErrorMessage = TEXT("Enum object is NULL");
                        UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - %s"), *ErrorMessage);
                    }
                }
                else if (JsonValue->Type == EJson::Number)
                {
                    // Allow setting enum by integer value
                    int64 EnumValue = JsonValue->AsNumber();
                    UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Setting enum from number: %lld"), EnumValue);
                    void* PropertyAddr = EnumProp->ContainerPtrToValuePtr<void>(ComponentTemplate);
                    EnumProp->GetUnderlyingProperty()->SetIntPropertyValue(
                        PropertyAddr,
                        EnumValue
                    );
                    bSuccess = true;
                }
                else
                {
                    ErrorMessage = TEXT("Enum property requires either a string name or integer value");
                    UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - %s"), *ErrorMessage);
                }
            }
            else if (FNumericProperty* NumericProp = CastField<FNumericProperty>(Property))
            {
                // Handle numeric properties
                UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Property is numeric: IsInteger=%d, IsFloat=%d"), 
                    NumericProp->IsInteger(), NumericProp->IsFloatingPoint());
                    
                if (JsonValue->Type == EJson::Number)
                {
                    double Value = JsonValue->AsNumber();
                    UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Setting numeric value: %f"), Value);
                    
                    if (NumericProp->IsInteger())
                    {
                        void* PropertyAddr = NumericProp->ContainerPtrToValuePtr<void>(ComponentTemplate);
                        NumericProp->SetIntPropertyValue(PropertyAddr, (int64)Value);
                        UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Set integer value: %lld"), (int64)Value);
                        bSuccess = true;
                    }
                    else if (NumericProp->IsFloatingPoint())
                    {
                        void* PropertyAddr = NumericProp->ContainerPtrToValuePtr<void>(ComponentTemplate);
                        NumericProp->SetFloatingPointPropertyValue(PropertyAddr, Value);
                        UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Set float value: %f"), Value);
                        bSuccess = true;
                    }
                }
                else
                {
                    ErrorMessage = TEXT("Numeric property requires a number value");
                    UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - %s"), *ErrorMessage);
                }
            }
            else
            {
                // Handle all other property types using default handler
                UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Using generic property handler for %s (Type: %s)"), 
                    *PropertyName, *Property->GetCPPType());
                bSuccess = FUnrealMCPCommonUtils::SetObjectProperty(ComponentTemplate, PropertyName, JsonValue, ErrorMessage);
                if (!bSuccess)
                {
                    UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - Failed to set property: %s"), *ErrorMessage);
                }
            }
        }
        catch (const std::exception& Ex)
        {
            UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - EXCEPTION: %s"), ANSI_TO_TCHAR(Ex.what()));
            return FUnrealMCPCommonUtils::CreateErrorResponse(
                FString::Printf(TEXT("Exception while setting property %s: %s"), *PropertyName, ANSI_TO_TCHAR(Ex.what())));
        }
        catch (...)
        {
            UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - UNKNOWN EXCEPTION occurred while setting property %s"), *PropertyName);
            return FUnrealMCPCommonUtils::CreateErrorResponse(
                FString::Printf(TEXT("Unknown exception while setting property %s"), *PropertyName));
        }

        if (bSuccess)
        {
            // Mark the blueprint as modified
            UE_LOG(LogTemp, Log, TEXT("SetComponentProperty - Successfully set property %s on component %s"), 
                *PropertyName, *ComponentName);
            FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

            TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
            ResultObj->SetStringField(TEXT("component"), ComponentName);
            ResultObj->SetStringField(TEXT("property"), PropertyName);
            ResultObj->SetBoolField(TEXT("success"), true);
            return ResultObj;
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - Failed to set property %s: %s"), 
                *PropertyName, *ErrorMessage);
            return FUnrealMCPCommonUtils::CreateErrorResponse(ErrorMessage);
        }
    }

    UE_LOG(LogTemp, Error, TEXT("SetComponentProperty - Missing 'property_value' parameter"));
    return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'property_value' parameter"));
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintCommands::HandleSetPhysicsProperties(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString ComponentName;
    if (!Params->TryGetStringField(TEXT("component_name"), ComponentName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'component_name' parameter"));
    }

    // Find the blueprint
    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    // Find the component
    USCS_Node* ComponentNode = nullptr;
    for (USCS_Node* Node : Blueprint->SimpleConstructionScript->GetAllNodes())
    {
        if (Node && Node->GetVariableName().ToString() == ComponentName)
        {
            ComponentNode = Node;
            break;
        }
    }

    if (!ComponentNode)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Component not found: %s"), *ComponentName));
    }

    UPrimitiveComponent* PrimComponent = Cast<UPrimitiveComponent>(ComponentNode->ComponentTemplate);
    if (!PrimComponent)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Component is not a primitive component"));
    }

    // Set physics properties
    if (Params->HasField(TEXT("simulate_physics")))
    {
        PrimComponent->SetSimulatePhysics(Params->GetBoolField(TEXT("simulate_physics")));
    }

    if (Params->HasField(TEXT("mass")))
    {
        float Mass = Params->GetNumberField(TEXT("mass"));
        // In UE5.5, use proper overrideMass instead of just scaling
        PrimComponent->SetMassOverrideInKg(NAME_None, Mass);
        UE_LOG(LogTemp, Display, TEXT("Set mass for component %s to %f kg"), *ComponentName, Mass);
    }

    if (Params->HasField(TEXT("linear_damping")))
    {
        PrimComponent->SetLinearDamping(Params->GetNumberField(TEXT("linear_damping")));
    }

    if (Params->HasField(TEXT("angular_damping")))
    {
        PrimComponent->SetAngularDamping(Params->GetNumberField(TEXT("angular_damping")));
    }

    // Mark the blueprint as modified
    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("component"), ComponentName);
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintCommands::HandleCompileBlueprint(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    // Find the blueprint
    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    // Compile the blueprint and actually capture the results - a bare CompileBlueprint() call
    // with no results log silently swallows errors, so this previously always reported
    // "compiled: true" even when the Blueprint had fatal compile errors.
    FCompilerResultsLog ResultsLog;
    ResultsLog.bLogInfoOnly = false;
    FKismetEditorUtilities::CompileBlueprint(Blueprint, EBlueprintCompileOptions::None, &ResultsLog);

    TArray<TSharedPtr<FJsonValue>> ErrorMessages;
    TArray<TSharedPtr<FJsonValue>> WarningMessages;
    for (const TSharedRef<FTokenizedMessage>& Message : ResultsLog.Messages)
    {
        if (Message->GetSeverity() == EMessageSeverity::Error)
        {
            ErrorMessages.Add(MakeShared<FJsonValueString>(Message->ToText().ToString()));
        }
        else if (Message->GetSeverity() == EMessageSeverity::Warning)
        {
            WarningMessages.Add(MakeShared<FJsonValueString>(Message->ToText().ToString()));
        }
    }

    const bool bSuccess = (ResultsLog.NumErrors == 0) && (Blueprint->Status != BS_Error);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("name"), BlueprintName);
    ResultObj->SetBoolField(TEXT("compiled"), bSuccess);
    ResultObj->SetNumberField(TEXT("num_errors"), ResultsLog.NumErrors);
    ResultObj->SetNumberField(TEXT("num_warnings"), ResultsLog.NumWarnings);
    if (ErrorMessages.Num() > 0)
    {
        ResultObj->SetArrayField(TEXT("errors"), ErrorMessages);
    }
    if (WarningMessages.Num() > 0)
    {
        ResultObj->SetArrayField(TEXT("warnings"), WarningMessages);
    }

    if (!bSuccess)
    {
        // Surface via the standard success/error protocol so the outer command dispatcher
        // (UnrealMCPBridge::ExecuteCommand) reports this as a failed command instead of masking
        // it behind a 200-OK-shaped "compiled": false the caller could miss.
        ResultObj->SetBoolField(TEXT("success"), false);
        FString CombinedError = ErrorMessages.Num() > 0 ? ErrorMessages[0]->AsString() : TEXT("Blueprint compile failed");
        if (ErrorMessages.Num() > 1)
        {
            CombinedError += FString::Printf(TEXT(" (and %d more error%s)"), ErrorMessages.Num() - 1, ErrorMessages.Num() - 1 == 1 ? TEXT("") : TEXT("s"));
        }
        ResultObj->SetStringField(TEXT("error"), CombinedError);
    }

    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintCommands::HandleSetBlueprintProperty(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString PropertyName;
    if (!Params->TryGetStringField(TEXT("property_name"), PropertyName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'property_name' parameter"));
    }

    // Find the blueprint
    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    // Get the default object
    UObject* DefaultObject = Blueprint->GeneratedClass->GetDefaultObject();
    if (!DefaultObject)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to get default object"));
    }

    // Set the property value
    if (Params->HasField(TEXT("property_value")))
    {
        TSharedPtr<FJsonValue> JsonValue = Params->Values.FindRef(TEXT("property_value"));
        
        FString ErrorMessage;
        if (FUnrealMCPCommonUtils::SetObjectProperty(DefaultObject, PropertyName, JsonValue, ErrorMessage))
        {
            // Mark the blueprint as modified
            FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

            TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
            ResultObj->SetStringField(TEXT("property"), PropertyName);
            ResultObj->SetBoolField(TEXT("success"), true);
            return ResultObj;
        }
        else
        {
            return FUnrealMCPCommonUtils::CreateErrorResponse(ErrorMessage);
        }
    }

    return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'property_value' parameter"));
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintCommands::HandleSetStaticMeshProperties(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString ComponentName;
    if (!Params->TryGetStringField(TEXT("component_name"), ComponentName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'component_name' parameter"));
    }

    // Find the blueprint
    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    // Find the component
    USCS_Node* ComponentNode = nullptr;
    for (USCS_Node* Node : Blueprint->SimpleConstructionScript->GetAllNodes())
    {
        if (Node && Node->GetVariableName().ToString() == ComponentName)
        {
            ComponentNode = Node;
            break;
        }
    }

    if (!ComponentNode)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Component not found: %s"), *ComponentName));
    }

    UStaticMeshComponent* MeshComponent = Cast<UStaticMeshComponent>(ComponentNode->ComponentTemplate);
    if (!MeshComponent)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Component is not a static mesh component"));
    }

    // Set static mesh properties
    if (Params->HasField(TEXT("static_mesh")))
    {
        FString MeshPath = Params->GetStringField(TEXT("static_mesh"));
        UStaticMesh* Mesh = Cast<UStaticMesh>(UEditorAssetLibrary::LoadAsset(MeshPath));
        if (Mesh)
        {
            MeshComponent->SetStaticMesh(Mesh);
        }
    }

    if (Params->HasField(TEXT("material")))
    {
        FString MaterialPath = Params->GetStringField(TEXT("material"));
        UMaterialInterface* Material = Cast<UMaterialInterface>(UEditorAssetLibrary::LoadAsset(MaterialPath));
        if (Material)
        {
            MeshComponent->SetMaterial(0, Material);
        }
    }

    // Mark the blueprint as modified
    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("component"), ComponentName);
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintCommands::HandleSetPawnProperties(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    // Find the blueprint
    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    // Get the default object
    UObject* DefaultObject = Blueprint->GeneratedClass->GetDefaultObject();
    if (!DefaultObject)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to get default object"));
    }

    // Track if any properties were set successfully
    bool bAnyPropertiesSet = false;
    TSharedPtr<FJsonObject> ResultsObj = MakeShared<FJsonObject>();
    
    // Set auto possess player if specified
    if (Params->HasField(TEXT("auto_possess_player")))
    {
        TSharedPtr<FJsonValue> AutoPossessValue = Params->Values.FindRef(TEXT("auto_possess_player"));
        
        FString ErrorMessage;
        if (FUnrealMCPCommonUtils::SetObjectProperty(DefaultObject, TEXT("AutoPossessPlayer"), AutoPossessValue, ErrorMessage))
        {
            bAnyPropertiesSet = true;
            TSharedPtr<FJsonObject> PropResultObj = MakeShared<FJsonObject>();
            PropResultObj->SetBoolField(TEXT("success"), true);
            ResultsObj->SetObjectField(TEXT("AutoPossessPlayer"), PropResultObj);
        }
        else
        {
            TSharedPtr<FJsonObject> PropResultObj = MakeShared<FJsonObject>();
            PropResultObj->SetBoolField(TEXT("success"), false);
            PropResultObj->SetStringField(TEXT("error"), ErrorMessage);
            ResultsObj->SetObjectField(TEXT("AutoPossessPlayer"), PropResultObj);
        }
    }
    
    // Set controller rotation properties
    const TCHAR* RotationProps[] = {
        TEXT("bUseControllerRotationYaw"),
        TEXT("bUseControllerRotationPitch"),
        TEXT("bUseControllerRotationRoll")
    };
    
    const TCHAR* ParamNames[] = {
        TEXT("use_controller_rotation_yaw"),
        TEXT("use_controller_rotation_pitch"),
        TEXT("use_controller_rotation_roll")
    };
    
    for (int32 i = 0; i < 3; i++)
    {
        if (Params->HasField(ParamNames[i]))
        {
            TSharedPtr<FJsonValue> Value = Params->Values.FindRef(ParamNames[i]);
            
            FString ErrorMessage;
            if (FUnrealMCPCommonUtils::SetObjectProperty(DefaultObject, RotationProps[i], Value, ErrorMessage))
            {
                bAnyPropertiesSet = true;
                TSharedPtr<FJsonObject> PropResultObj = MakeShared<FJsonObject>();
                PropResultObj->SetBoolField(TEXT("success"), true);
                ResultsObj->SetObjectField(RotationProps[i], PropResultObj);
            }
            else
            {
                TSharedPtr<FJsonObject> PropResultObj = MakeShared<FJsonObject>();
                PropResultObj->SetBoolField(TEXT("success"), false);
                PropResultObj->SetStringField(TEXT("error"), ErrorMessage);
                ResultsObj->SetObjectField(RotationProps[i], PropResultObj);
            }
        }
    }
    
    // Set can be damaged property
    if (Params->HasField(TEXT("can_be_damaged")))
    {
        TSharedPtr<FJsonValue> Value = Params->Values.FindRef(TEXT("can_be_damaged"));
        
        FString ErrorMessage;
        if (FUnrealMCPCommonUtils::SetObjectProperty(DefaultObject, TEXT("bCanBeDamaged"), Value, ErrorMessage))
        {
            bAnyPropertiesSet = true;
            TSharedPtr<FJsonObject> PropResultObj = MakeShared<FJsonObject>();
            PropResultObj->SetBoolField(TEXT("success"), true);
            ResultsObj->SetObjectField(TEXT("bCanBeDamaged"), PropResultObj);
        }
        else
        {
            TSharedPtr<FJsonObject> PropResultObj = MakeShared<FJsonObject>();
            PropResultObj->SetBoolField(TEXT("success"), false);
            PropResultObj->SetStringField(TEXT("error"), ErrorMessage);
            ResultsObj->SetObjectField(TEXT("bCanBeDamaged"), PropResultObj);
        }
    }

    // Mark the blueprint as modified if any properties were set
    if (bAnyPropertiesSet)
    {
        FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);
    }
    else if (ResultsObj->Values.Num() == 0)
    {
        // No properties were specified
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("No properties specified to set"));
    }

    TSharedPtr<FJsonObject> ResponseObj = MakeShared<FJsonObject>();
    ResponseObj->SetStringField(TEXT("blueprint"), BlueprintName);
    ResponseObj->SetBoolField(TEXT("success"), bAnyPropertiesSet);
    ResponseObj->SetObjectField(TEXT("results"), ResultsObj);
    return ResponseObj;
}

namespace
{
    // Loads a DataTable from a plain path (e.g. "/Game/.../DT_Foo") or a full
    // object path (e.g. "/Game/.../DT_Foo.DT_Foo") - accepts whichever form the caller sent.
    UDataTable* LoadDataTableFromPath(const FString& DataTablePath)
    {
        UDataTable* DataTable = LoadObject<UDataTable>(nullptr, *DataTablePath);
        if (!DataTable)
        {
            FString AssetName = FPaths::GetCleanFilename(DataTablePath);
            FString FullObjectPath = FString::Printf(TEXT("%s.%s"), *DataTablePath, *AssetName);
            DataTable = LoadObject<UDataTable>(nullptr, *FullObjectPath);
        }
        return DataTable;
    }
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintCommands::HandleGetDataTableRow(const TSharedPtr<FJsonObject>& Params)
{
    FString DataTablePath;
    if (!Params->TryGetStringField(TEXT("data_table_path"), DataTablePath))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'data_table_path' parameter"));
    }

    FString RowName;
    if (!Params->TryGetStringField(TEXT("row_name"), RowName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'row_name' parameter"));
    }

    UDataTable* DataTable = LoadDataTableFromPath(DataTablePath);
    if (!DataTable)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("DataTable not found: %s"), *DataTablePath));
    }

    uint8* RowPtr = DataTable->FindRowUnchecked(FName(*RowName));
    if (!RowPtr)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Row not found: %s"), *RowName));
    }

    const UScriptStruct* RowStruct = DataTable->GetRowStruct();
    TSharedRef<FJsonObject> RowJsonObject = MakeShared<FJsonObject>();
    if (!FJsonObjectConverter::UStructToJsonObject(RowStruct, RowPtr, RowJsonObject, 0, 0))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to convert row to JSON"));
    }

    TSharedPtr<FJsonObject> ResponseObj = MakeShared<FJsonObject>();
    ResponseObj->SetStringField(TEXT("data_table_path"), DataTablePath);
    ResponseObj->SetStringField(TEXT("row_name"), RowName);
    ResponseObj->SetStringField(TEXT("row_struct"), RowStruct->GetName());
    ResponseObj->SetObjectField(TEXT("row_data"), RowJsonObject);
    return ResponseObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintCommands::HandleSetDataTableRow(const TSharedPtr<FJsonObject>& Params)
{
    FString DataTablePath;
    if (!Params->TryGetStringField(TEXT("data_table_path"), DataTablePath))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'data_table_path' parameter"));
    }

    FString RowName;
    if (!Params->TryGetStringField(TEXT("row_name"), RowName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'row_name' parameter"));
    }

    const TSharedPtr<FJsonObject>* RowDataObj;
    if (!Params->TryGetObjectField(TEXT("row_data"), RowDataObj))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'row_data' parameter"));
    }

    UDataTable* DataTable = LoadDataTableFromPath(DataTablePath);
    if (!DataTable)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("DataTable not found: %s"), *DataTablePath));
    }

    uint8* RowPtr = DataTable->FindRowUnchecked(FName(*RowName));
    if (!RowPtr)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Row not found: %s"), *RowName));
    }

    const UScriptStruct* RowStruct = DataTable->GetRowStruct();

    // Only the fields present in row_data are touched - every other field on the
    // row keeps its existing value (this is a patch, not a full row replacement).
    if (!FJsonObjectConverter::JsonObjectToUStruct(RowDataObj->ToSharedRef(), RowStruct, RowPtr, 0, 0))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to apply row_data onto the row (check field names/types match the struct)"));
    }

    DataTable->Modify();
    UPackage* Package = DataTable->GetOutermost();
    Package->MarkPackageDirty();

    FString PackageFileName = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
    FSavePackageArgs SaveArgs;
    SaveArgs.TopLevelFlags = RF_Standalone;
    SaveArgs.Error = GError;
    bool bSaved = UPackage::SavePackage(Package, DataTable, *PackageFileName, SaveArgs);

    TSharedRef<FJsonObject> UpdatedRowJsonObject = MakeShared<FJsonObject>();
    FJsonObjectConverter::UStructToJsonObject(RowStruct, RowPtr, UpdatedRowJsonObject, 0, 0);

    TSharedPtr<FJsonObject> ResponseObj = MakeShared<FJsonObject>();
    ResponseObj->SetStringField(TEXT("data_table_path"), DataTablePath);
    ResponseObj->SetStringField(TEXT("row_name"), RowName);
    ResponseObj->SetBoolField(TEXT("success"), true);
    ResponseObj->SetBoolField(TEXT("saved"), bSaved);
    ResponseObj->SetObjectField(TEXT("row_data"), UpdatedRowJsonObject);
    return ResponseObj;
} 
// ---------------------------------------------------------------------------
// DataTable row lifecycle commands (added 2026-12-28)
//
// get/set above can only read or patch a row that already exists. These three
// create, rename and delete the rows themselves, so a table can be filled in
// from a script instead of row-by-row by hand in the editor.
// ---------------------------------------------------------------------------

namespace
{
    // A row built off to the side before it is handed to UDataTable::AddRow, which
    // copies it in. InitializeStruct gives every field the struct's own default - for a
    // UserDefinedStruct that means the defaults set in the struct editor, not zeroed
    // memory - so fields the caller leaves out come out right.
    uint8* AllocScratchRow(const UScriptStruct* RowStruct)
    {
        uint8* ScratchRow = static_cast<uint8*>(FMemory::Malloc(RowStruct->GetStructureSize(), static_cast<uint32>(RowStruct->GetMinAlignment())));
        RowStruct->InitializeStruct(ScratchRow);
        return ScratchRow;
    }

    void FreeScratchRow(const UScriptStruct* RowStruct, uint8* ScratchRow)
    {
        RowStruct->DestroyStruct(ScratchRow);
        FMemory::Free(ScratchRow);
    }

    // The same dirty + save flow HandleSetDataTableRow uses, so every DataTable command
    // writes the asset back out the same way.
    bool SaveDataTablePackage(UDataTable* DataTable)
    {
        UPackage* Package = DataTable->GetOutermost();
        Package->MarkPackageDirty();

        FString PackageFileName = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
        FSavePackageArgs SaveArgs;
        SaveArgs.TopLevelFlags = RF_Standalone;
        SaveArgs.Error = GError;
        return UPackage::SavePackage(Package, DataTable, *PackageFileName, SaveArgs);
    }

    // Resolves the table and its row struct together. UDataTable::AddRow asserts when the
    // row type it is handed is not the table's own struct, and a table with no RowStruct
    // reports FTableRowBase instead, so that case has to be refused here rather than
    // taken down to the assert.
    UDataTable* LoadDataTableAndRowStruct(const FString& DataTablePath, const UScriptStruct*& OutRowStruct, TSharedPtr<FJsonObject>& OutError)
    {
        UDataTable* DataTable = LoadDataTableFromPath(DataTablePath);
        if (!DataTable)
        {
            OutError = FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("DataTable not found: %s"), *DataTablePath));
            return nullptr;
        }

        OutRowStruct = DataTable->GetRowStruct();
        if (!OutRowStruct)
        {
            OutError = FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("DataTable has no row struct set: %s"), *DataTablePath));
            return nullptr;
        }

        return DataTable;
    }

    // Row names are trimmed before use - a stray leading or trailing space would make a
    // key the caller cannot type again.
    bool GetRowNameField(const TSharedPtr<FJsonObject>& Params, const TCHAR* FieldName, FString& OutRowName, TSharedPtr<FJsonObject>& OutError)
    {
        if (!Params->TryGetStringField(FieldName, OutRowName))
        {
            OutError = FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Missing '%s' parameter"), FieldName));
            return false;
        }

        OutRowName.TrimStartAndEndInline();
        if (OutRowName.IsEmpty())
        {
            OutError = FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("'%s' cannot be empty"), FieldName));
            return false;
        }

        return true;
    }

    TSharedRef<FJsonObject> RowToJson(const UScriptStruct* RowStruct, const uint8* RowPtr)
    {
        TSharedRef<FJsonObject> RowJsonObject = MakeShared<FJsonObject>();
        if (RowPtr)
        {
            FJsonObjectConverter::UStructToJsonObject(RowStruct, RowPtr, RowJsonObject, 0, 0);
        }
        return RowJsonObject;
    }
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintCommands::HandleAddDataTableRow(const TSharedPtr<FJsonObject>& Params)
{
    FString DataTablePath;
    if (!Params->TryGetStringField(TEXT("data_table_path"), DataTablePath))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'data_table_path' parameter"));
    }

    FString RowName;
    TSharedPtr<FJsonObject> ErrorResponse;
    if (!GetRowNameField(Params, TEXT("row_name"), RowName, ErrorResponse))
    {
        return ErrorResponse;
    }

    // row_data is optional: with none, the new row is all struct defaults.
    const TSharedPtr<FJsonObject>* RowDataObj = nullptr;
    const bool bHasRowData = Params->TryGetObjectField(TEXT("row_data"), RowDataObj);

    const UScriptStruct* RowStruct = nullptr;
    UDataTable* DataTable = LoadDataTableAndRowStruct(DataTablePath, RowStruct, ErrorResponse);
    if (!DataTable)
    {
        return ErrorResponse;
    }

    // AddRow overwrites an existing key without a word, so refuse here instead: adding a
    // row that is already there is a mistake, not an edit. set_data_table_row is the way
    // to change one.
    const FName RowKey(*RowName);
    if (DataTable->GetRowMap().Contains(RowKey))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Row already exists: %s (use set_data_table_row to change it)"), *RowName));
    }

    uint8* ScratchRow = AllocScratchRow(RowStruct);
    if (bHasRowData && !FJsonObjectConverter::JsonObjectToUStruct(RowDataObj->ToSharedRef(), RowStruct, ScratchRow, 0, 0))
    {
        FreeScratchRow(RowStruct, ScratchRow);
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to apply row_data onto the new row (check field names/types match the struct)"));
    }

    DataTable->Modify();
    DataTable->AddRow(RowKey, ScratchRow, RowStruct);
    FreeScratchRow(RowStruct, ScratchRow);

    const bool bSaved = SaveDataTablePackage(DataTable);

    TSharedPtr<FJsonObject> ResponseObj = MakeShared<FJsonObject>();
    ResponseObj->SetStringField(TEXT("data_table_path"), DataTablePath);
    ResponseObj->SetStringField(TEXT("row_name"), RowName);
    ResponseObj->SetStringField(TEXT("row_struct"), RowStruct->GetName());
    ResponseObj->SetBoolField(TEXT("success"), true);
    ResponseObj->SetBoolField(TEXT("saved"), bSaved);
    ResponseObj->SetObjectField(TEXT("row_data"), RowToJson(RowStruct, DataTable->FindRowUnchecked(RowKey)));
    return ResponseObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintCommands::HandleRenameDataTableRow(const TSharedPtr<FJsonObject>& Params)
{
    FString DataTablePath;
    if (!Params->TryGetStringField(TEXT("data_table_path"), DataTablePath))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'data_table_path' parameter"));
    }

    FString OldRowName;
    TSharedPtr<FJsonObject> ErrorResponse;
    if (!GetRowNameField(Params, TEXT("old_row_name"), OldRowName, ErrorResponse))
    {
        return ErrorResponse;
    }

    FString NewRowName;
    if (!GetRowNameField(Params, TEXT("new_row_name"), NewRowName, ErrorResponse))
    {
        return ErrorResponse;
    }

    const UScriptStruct* RowStruct = nullptr;
    UDataTable* DataTable = LoadDataTableAndRowStruct(DataTablePath, RowStruct, ErrorResponse);
    if (!DataTable)
    {
        return ErrorResponse;
    }

    const FName OldRowKey(*OldRowName);
    const FName NewRowKey(*NewRowName);

    uint8* OldRowPtr = DataTable->FindRowUnchecked(OldRowKey);
    if (!OldRowPtr)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Row not found: %s"), *OldRowName));
    }

    if (OldRowName.Equals(NewRowName, ESearchCase::CaseSensitive))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("new_row_name is the same as old_row_name: %s"), *NewRowName));
    }

    // FName compares without case, so a rename that only changes case ("item_01" ->
    // "Item_01") lands on the key the row already holds. That is a real rename - the
    // table shows the new spelling - so the clash check has to skip that case, or it
    // would report the row as colliding with itself.
    if (OldRowKey != NewRowKey && DataTable->GetRowMap().Contains(NewRowKey))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Row already exists: %s"), *NewRowName));
    }

    // UDataTable has no rename, so the row is copied out, the old key dropped and the
    // copy put back under the new key. The copy has to be taken first: RemoveRow
    // destroys and frees the row memory.
    uint8* ScratchRow = AllocScratchRow(RowStruct);
    RowStruct->CopyScriptStruct(ScratchRow, OldRowPtr);

    DataTable->Modify();
    // Remove before add, not after: the row map hands a freed slot back to the next
    // insert, so the renamed row keeps the place the old one held instead of dropping to
    // the bottom of the table.
    DataTable->RemoveRow(OldRowKey);
    DataTable->AddRow(NewRowKey, ScratchRow, RowStruct);
    FreeScratchRow(RowStruct, ScratchRow);

    const bool bSaved = SaveDataTablePackage(DataTable);

    TSharedPtr<FJsonObject> ResponseObj = MakeShared<FJsonObject>();
    ResponseObj->SetStringField(TEXT("data_table_path"), DataTablePath);
    ResponseObj->SetStringField(TEXT("old_row_name"), OldRowName);
    ResponseObj->SetStringField(TEXT("row_name"), NewRowName);
    ResponseObj->SetStringField(TEXT("row_struct"), RowStruct->GetName());
    ResponseObj->SetBoolField(TEXT("success"), true);
    ResponseObj->SetBoolField(TEXT("saved"), bSaved);
    ResponseObj->SetObjectField(TEXT("row_data"), RowToJson(RowStruct, DataTable->FindRowUnchecked(NewRowKey)));
    return ResponseObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintCommands::HandleRemoveDataTableRow(const TSharedPtr<FJsonObject>& Params)
{
    FString DataTablePath;
    if (!Params->TryGetStringField(TEXT("data_table_path"), DataTablePath))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'data_table_path' parameter"));
    }

    FString RowName;
    TSharedPtr<FJsonObject> ErrorResponse;
    if (!GetRowNameField(Params, TEXT("row_name"), RowName, ErrorResponse))
    {
        return ErrorResponse;
    }

    const UScriptStruct* RowStruct = nullptr;
    UDataTable* DataTable = LoadDataTableAndRowStruct(DataTablePath, RowStruct, ErrorResponse);
    if (!DataTable)
    {
        return ErrorResponse;
    }

    // RemoveRow just returns when the key is not there, which would make a typo look
    // like a successful delete.
    const FName RowKey(*RowName);
    uint8* RowPtr = DataTable->FindRowUnchecked(RowKey);
    if (!RowPtr)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Row not found: %s"), *RowName));
    }

    // Read the row out before it goes, so the caller gets back what was deleted.
    TSharedRef<FJsonObject> RemovedRowJson = RowToJson(RowStruct, RowPtr);

    DataTable->Modify();
    DataTable->RemoveRow(RowKey);

    const bool bSaved = SaveDataTablePackage(DataTable);

    TSharedPtr<FJsonObject> ResponseObj = MakeShared<FJsonObject>();
    ResponseObj->SetStringField(TEXT("data_table_path"), DataTablePath);
    ResponseObj->SetStringField(TEXT("row_name"), RowName);
    ResponseObj->SetStringField(TEXT("row_struct"), RowStruct->GetName());
    ResponseObj->SetBoolField(TEXT("success"), true);
    ResponseObj->SetBoolField(TEXT("saved"), bSaved);
    ResponseObj->SetObjectField(TEXT("removed_row_data"), RemovedRowJson);
    return ResponseObj;
}

// ---------------------------------------------------------------------------
// User Defined Struct commands (added 2026-12-06)
// ---------------------------------------------------------------------------

namespace
{
    // Adds one field to a UserDefinedStruct and renames it to the requested name.
    // FStructureEditorUtils::AddVariable always appends an auto-named member, so the
    // rename step is what actually gives the field the name the caller asked for.
    bool AddFieldToUserStruct(UUserDefinedStruct* Struct, const TSharedPtr<FJsonObject>& FieldObj, FString& OutError)
    {
        FString FieldName;
        FString FieldType;
        if (!FieldObj->TryGetStringField(TEXT("name"), FieldName) || !FieldObj->TryGetStringField(TEXT("type"), FieldType))
        {
            OutError = TEXT("Each field needs 'name' and 'type'");
            return false;
        }

        FString ContainerType;
        FieldObj->TryGetStringField(TEXT("container_type"), ContainerType);
        FString MapValueType;
        FieldObj->TryGetStringField(TEXT("map_value_type"), MapValueType);

        FEdGraphPinType PinType;
        if (!FUnrealMCPCommonUtils::ParsePinType(FieldType, ContainerType, MapValueType, PinType, OutError))
        {
            OutError = FString::Printf(TEXT("Field '%s': %s"), *FieldName, *OutError);
            return false;
        }

        const int32 CountBefore = FStructureEditorUtils::GetVarDesc(Struct).Num();
        if (!FStructureEditorUtils::AddVariable(Struct, PinType))
        {
            OutError = FString::Printf(TEXT("Failed to add field: %s"), *FieldName);
            return false;
        }

        const TArray<FStructVariableDescription>& Descs = FStructureEditorUtils::GetVarDesc(Struct);
        if (Descs.Num() != CountBefore + 1)
        {
            OutError = FString::Printf(TEXT("Field '%s' was not appended as expected"), *FieldName);
            return false;
        }

        const FGuid NewGuid = Descs.Last().VarGuid;
        if (!FStructureEditorUtils::RenameVariable(Struct, NewGuid, FieldName))
        {
            OutError = FString::Printf(TEXT("Field added but could not be renamed to: %s"), *FieldName);
            return false;
        }

        FString DefaultValue;
        if (FieldObj->TryGetStringField(TEXT("default_value"), DefaultValue) && !DefaultValue.IsEmpty())
        {
            FStructureEditorUtils::ChangeVariableDefaultValue(Struct, NewGuid, DefaultValue);
        }

        return true;
    }
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintCommands::HandleCreateUserDefinedStruct(const TSharedPtr<FJsonObject>& Params)
{
    FString StructName;
    if (!Params->TryGetStringField(TEXT("name"), StructName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'name' parameter"));
    }

    FString FolderPath;
    if (!Params->TryGetStringField(TEXT("path"), FolderPath))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'path' parameter (content folder, e.g. /Game/Dev/Data)"));
    }
    if (!FolderPath.StartsWith(TEXT("/")))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("'path' must be a content path starting with / (e.g. /Game/Dev/Data)"));
    }
    FolderPath.RemoveFromEnd(TEXT("/"));

    const FString FullAssetPath = FString::Printf(TEXT("%s/%s"), *FolderPath, *StructName);
    if (UEditorAssetLibrary::DoesAssetExist(FullAssetPath))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Asset already exists: %s"), *FullAssetPath));
    }

    UStructureFactory* Factory = NewObject<UStructureFactory>();
    UPackage* Package = CreatePackage(*FullAssetPath);
    if (!Package)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Failed to create package: %s"), *FullAssetPath));
    }

    UUserDefinedStruct* NewStruct = Cast<UUserDefinedStruct>(
        Factory->FactoryCreateNew(UUserDefinedStruct::StaticClass(), Package, *StructName, RF_Standalone | RF_Public, nullptr, GWarn));
    if (!NewStruct)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create struct asset"));
    }

    // The factory seeds the struct with one placeholder member. Remember it so it can
    // be removed once the caller's own fields are in (a struct may not be left empty,
    // so the removal has to happen after, not before).
    TArray<FGuid> PlaceholderGuids;
    for (const FStructVariableDescription& Desc : FStructureEditorUtils::GetVarDesc(NewStruct))
    {
        PlaceholderGuids.Add(Desc.VarGuid);
    }

    TArray<FString> AddedFields;
    const TArray<TSharedPtr<FJsonValue>>* FieldsArray = nullptr;
    if (Params->TryGetArrayField(TEXT("fields"), FieldsArray) && FieldsArray)
    {
        for (const TSharedPtr<FJsonValue>& Value : *FieldsArray)
        {
            const TSharedPtr<FJsonObject>* FieldObj = nullptr;
            if (!Value.IsValid() || !Value->TryGetObject(FieldObj) || !FieldObj)
            {
                return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Each entry of 'fields' must be an object with 'name' and 'type'"));
            }

            FString FieldError;
            if (!AddFieldToUserStruct(NewStruct, *FieldObj, FieldError))
            {
                return FUnrealMCPCommonUtils::CreateErrorResponse(FieldError);
            }

            FString FieldName;
            (*FieldObj)->TryGetStringField(TEXT("name"), FieldName);
            AddedFields.Add(FieldName);
        }
    }

    if (AddedFields.Num() > 0)
    {
        for (const FGuid& PlaceholderGuid : PlaceholderGuids)
        {
            FStructureEditorUtils::RemoveVariable(NewStruct, PlaceholderGuid);
        }
    }

    FAssetRegistryModule::AssetCreated(NewStruct);
    Package->MarkPackageDirty();

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("name"), StructName);
    ResultObj->SetStringField(TEXT("path"), FullAssetPath);

    TArray<TSharedPtr<FJsonValue>> FieldsJson;
    for (const FStructVariableDescription& Desc : FStructureEditorUtils::GetVarDesc(NewStruct))
    {
        FieldsJson.Add(MakeShared<FJsonValueString>(Desc.FriendlyName));
    }
    ResultObj->SetArrayField(TEXT("fields"), FieldsJson);
    ResultObj->SetNumberField(TEXT("field_count"), FieldsJson.Num());
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintCommands::HandleAddStructVariable(const TSharedPtr<FJsonObject>& Params)
{
    FString StructPath;
    if (!Params->TryGetStringField(TEXT("struct_path"), StructPath))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'struct_path' parameter"));
    }

    UObject* Found = FUnrealMCPCommonUtils::FindAssetByNameOrPath(StructPath, UUserDefinedStruct::StaticClass());
    UUserDefinedStruct* Struct = Cast<UUserDefinedStruct>(Found);
    if (!Struct)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(
            FString::Printf(TEXT("User Defined Struct not found: %s"), *StructPath));
    }

    TSharedPtr<FJsonObject> FieldObj = MakeShared<FJsonObject>();
    FString FieldName;
    if (!Params->TryGetStringField(TEXT("field_name"), FieldName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'field_name' parameter"));
    }
    FString FieldType;
    if (!Params->TryGetStringField(TEXT("field_type"), FieldType))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'field_type' parameter"));
    }
    FieldObj->SetStringField(TEXT("name"), FieldName);
    FieldObj->SetStringField(TEXT("type"), FieldType);

    FString ContainerType;
    if (Params->TryGetStringField(TEXT("container_type"), ContainerType))
    {
        FieldObj->SetStringField(TEXT("container_type"), ContainerType);
    }
    FString MapValueType;
    if (Params->TryGetStringField(TEXT("map_value_type"), MapValueType))
    {
        FieldObj->SetStringField(TEXT("map_value_type"), MapValueType);
    }
    FString DefaultValue;
    if (Params->TryGetStringField(TEXT("default_value"), DefaultValue))
    {
        FieldObj->SetStringField(TEXT("default_value"), DefaultValue);
    }

    FString FieldError;
    if (!AddFieldToUserStruct(Struct, FieldObj, FieldError))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FieldError);
    }

    Struct->MarkPackageDirty();

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("struct_path"), Struct->GetPathName());
    ResultObj->SetStringField(TEXT("field_name"), FieldName);

    TArray<TSharedPtr<FJsonValue>> FieldsJson;
    for (const FStructVariableDescription& Desc : FStructureEditorUtils::GetVarDesc(Struct))
    {
        FieldsJson.Add(MakeShared<FJsonValueString>(Desc.FriendlyName));
    }
    ResultObj->SetArrayField(TEXT("fields"), FieldsJson);
    return ResultObj;
}
