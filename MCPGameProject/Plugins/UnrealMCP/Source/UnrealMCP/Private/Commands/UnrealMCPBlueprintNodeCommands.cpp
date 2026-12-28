#include "Commands/UnrealMCPBlueprintNodeCommands.h"
#include "Commands/UnrealMCPCommonUtils.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "K2Node_Event.h"
#include "K2Node_CallFunction.h"
#include "K2Node_VariableGet.h"
#include "K2Node_VariableSet.h"
#include "K2Node_InputAction.h"
#include "K2Node_Self.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_ExecutionSequence.h"
#include "K2Node_Variable.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_FunctionResult.h"
#include "K2Node_MakeStruct.h"
#include "K2Node_BreakStruct.h"
#include "K2Node_DynamicCast.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_BaseMCDelegate.h"
#include "K2Node_AddDelegate.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "UObject/UnrealType.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "GameFramework/InputSettings.h"
#include "Camera/CameraActor.h"
#include "Kismet/GameplayStatics.h"
#include "EdGraphSchema_K2.h"

// Declare the log category
DEFINE_LOG_CATEGORY_STATIC(LogUnrealMCP, Log, All);

FUnrealMCPBlueprintNodeCommands::FUnrealMCPBlueprintNodeCommands()
{
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleCommand(const FString& CommandType, const TSharedPtr<FJsonObject>& Params)
{
    if (CommandType == TEXT("connect_blueprint_nodes"))
    {
        return HandleConnectBlueprintNodes(Params);
    }
    else if (CommandType == TEXT("add_blueprint_get_self_component_reference"))
    {
        return HandleAddBlueprintGetSelfComponentReference(Params);
    }
    else if (CommandType == TEXT("add_blueprint_event_node"))
    {
        return HandleAddBlueprintEvent(Params);
    }
    else if (CommandType == TEXT("add_blueprint_function_node"))
    {
        return HandleAddBlueprintFunctionCall(Params);
    }
    else if (CommandType == TEXT("delete_blueprint_variable"))
    {
        return HandleDeleteBlueprintVariable(Params);
    }
    else if (CommandType == TEXT("add_blueprint_cast_node"))
    {
        return HandleAddBlueprintCastNode(Params);
    }
    else if (CommandType == TEXT("add_blueprint_struct_node"))
    {
        return HandleAddBlueprintStructNode(Params);
    }
    else if (CommandType == TEXT("create_blueprint_function"))
    {
        return HandleCreateBlueprintFunction(Params);
    }
    else if (CommandType == TEXT("add_blueprint_variable"))
    {
        return HandleAddBlueprintVariable(Params);
    }
    else if (CommandType == TEXT("add_blueprint_input_action_node"))
    {
        return HandleAddBlueprintInputActionNode(Params);
    }
    else if (CommandType == TEXT("add_blueprint_self_reference"))
    {
        return HandleAddBlueprintSelfReference(Params);
    }
    else if (CommandType == TEXT("add_blueprint_branch_node"))
    {
        return HandleAddBlueprintBranchNode(Params);
    }
    else if (CommandType == TEXT("add_blueprint_sequence_node"))
    {
        return HandleAddBlueprintSequenceNode(Params);
    }
    else if (CommandType == TEXT("find_blueprint_nodes"))
    {
        return HandleFindBlueprintNodes(Params);
    }
    else if (CommandType == TEXT("list_blueprint_graphs"))
    {
        return HandleListBlueprintGraphs(Params);
    }
    else if (CommandType == TEXT("add_blueprint_variable_get_node"))
    {
        return HandleAddBlueprintVariableGetNode(Params);
    }
    else if (CommandType == TEXT("add_blueprint_variable_set_node"))
    {
        return HandleAddBlueprintVariableSetNode(Params);
    }
    else if (CommandType == TEXT("break_blueprint_pin_links"))
    {
        return HandleBreakBlueprintPinLinks(Params);
    }
    else if (CommandType == TEXT("delete_blueprint_node"))
    {
        return HandleDeleteBlueprintNode(Params);
    }
    else if (CommandType == TEXT("set_blueprint_pin_default"))
    {
        return HandleSetBlueprintPinDefault(Params);
    }
    else if (CommandType == TEXT("set_blueprint_node_position"))
    {
        return HandleSetBlueprintNodePosition(Params);
    }
    else if (CommandType == TEXT("add_blueprint_custom_event_node"))
    {
        return HandleAddBlueprintCustomEventNode(Params);
    }
    else if (CommandType == TEXT("add_blueprint_enhanced_input_action_node"))
    {
        return HandleAddBlueprintEnhancedInputActionNode(Params);
    }
    else if (CommandType == TEXT("add_blueprint_event_dispatcher_binding"))
    {
        return HandleAddBlueprintEventDispatcherBinding(Params);
    }

    return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Unknown blueprint node command: %s"), *CommandType));
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleConnectBlueprintNodes(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString SourceNodeId;
    if (!Params->TryGetStringField(TEXT("source_node_id"), SourceNodeId))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'source_node_id' parameter"));
    }

    FString TargetNodeId;
    if (!Params->TryGetStringField(TEXT("target_node_id"), TargetNodeId))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'target_node_id' parameter"));
    }

    FString SourcePinName;
    if (!Params->TryGetStringField(TEXT("source_pin"), SourcePinName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'source_pin' parameter"));
    }

    FString TargetPinName;
    if (!Params->TryGetStringField(TEXT("target_pin"), TargetPinName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'target_pin' parameter"));
    }

    // Find the blueprint
    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    // Get the target graph (defaults to the event graph; pass graph_name to target a custom function graph)
    FString GraphName;
    Params->TryGetStringField(TEXT("graph_name"), GraphName);
    UEdGraph* EventGraph = FUnrealMCPCommonUtils::FindGraph(Blueprint, GraphName);
    if (!EventGraph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Graph not found: %s"), *GraphName));
    }

    // Find the nodes
    UEdGraphNode* SourceNode = nullptr;
    UEdGraphNode* TargetNode = nullptr;
    for (UEdGraphNode* Node : EventGraph->Nodes)
    {
        if (Node->NodeGuid.ToString() == SourceNodeId)
        {
            SourceNode = Node;
        }
        else if (Node->NodeGuid.ToString() == TargetNodeId)
        {
            TargetNode = Node;
        }
    }

    if (!SourceNode || !TargetNode)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Source or target node not found"));
    }

    // Connect the nodes
    if (FUnrealMCPCommonUtils::ConnectGraphNodes(EventGraph, SourceNode, SourcePinName, TargetNode, TargetPinName))
    {
        // Mark the blueprint as modified
        FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

        TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
        ResultObj->SetStringField(TEXT("source_node_id"), SourceNodeId);
        ResultObj->SetStringField(TEXT("target_node_id"), TargetNodeId);
        return ResultObj;
    }

    return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to connect nodes"));
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleAddBlueprintGetSelfComponentReference(const TSharedPtr<FJsonObject>& Params)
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

    // Get position parameters (optional)
    FVector2D NodePosition(0.0f, 0.0f);
    if (Params->HasField(TEXT("node_position")))
    {
        NodePosition = FUnrealMCPCommonUtils::GetVector2DFromJson(Params, TEXT("node_position"));
    }

    // Find the blueprint
    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    // Get the target graph (defaults to the event graph; pass graph_name to target a custom function graph)
    FString GraphName;
    Params->TryGetStringField(TEXT("graph_name"), GraphName);
    UEdGraph* EventGraph = FUnrealMCPCommonUtils::FindGraph(Blueprint, GraphName);
    if (!EventGraph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Graph not found: %s"), *GraphName));
    }

    // We'll skip component verification since the GetAllNodes API may have changed in UE5.5

    // Create the variable get node directly
    UK2Node_VariableGet* GetComponentNode = NewObject<UK2Node_VariableGet>(EventGraph);
    if (!GetComponentNode)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create get component node"));
    }
    
    // Set up the variable reference properly for UE5.5
    FMemberReference& VarRef = GetComponentNode->VariableReference;
    VarRef.SetSelfMember(FName(*ComponentName));
    
    // Set node position
    GetComponentNode->NodePosX = NodePosition.X;
    GetComponentNode->NodePosY = NodePosition.Y;
    
    // Add to graph
    EventGraph->AddNode(GetComponentNode);
    GetComponentNode->CreateNewGuid();
    GetComponentNode->PostPlacedNewNode();
    GetComponentNode->AllocateDefaultPins();
    
    // Explicitly reconstruct node for UE5.5
    GetComponentNode->ReconstructNode();
    
    // Mark the blueprint as modified
    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("node_id"), GetComponentNode->NodeGuid.ToString());
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleAddBlueprintEvent(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString EventName;
    if (!Params->TryGetStringField(TEXT("event_name"), EventName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'event_name' parameter"));
    }

    // Get position parameters (optional)
    FVector2D NodePosition(0.0f, 0.0f);
    if (Params->HasField(TEXT("node_position")))
    {
        NodePosition = FUnrealMCPCommonUtils::GetVector2DFromJson(Params, TEXT("node_position"));
    }

    // Find the blueprint
    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    // Get the event graph
    UEdGraph* EventGraph = FUnrealMCPCommonUtils::FindOrCreateEventGraph(Blueprint);
    if (!EventGraph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to get event graph"));
    }

    // Create the event node
    UK2Node_Event* EventNode = FUnrealMCPCommonUtils::CreateEventNode(EventGraph, EventName, NodePosition);
    if (!EventNode)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create event node"));
    }

    // Mark the blueprint as modified
    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("node_id"), EventNode->NodeGuid.ToString());
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleAddBlueprintFunctionCall(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString FunctionName;
    if (!Params->TryGetStringField(TEXT("function_name"), FunctionName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'function_name' parameter"));
    }

    // Get position parameters (optional)
    FVector2D NodePosition(0.0f, 0.0f);
    if (Params->HasField(TEXT("node_position")))
    {
        NodePosition = FUnrealMCPCommonUtils::GetVector2DFromJson(Params, TEXT("node_position"));
    }

    // Check for target parameter (optional)
    FString Target;
    Params->TryGetStringField(TEXT("target"), Target);

    // Find the blueprint
    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    // Get the target graph (defaults to the event graph; pass graph_name to target a custom function graph)
    FString GraphName;
    Params->TryGetStringField(TEXT("graph_name"), GraphName);
    UEdGraph* EventGraph = FUnrealMCPCommonUtils::FindGraph(Blueprint, GraphName);
    if (!EventGraph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Graph not found: %s"), *GraphName));
    }

    // Find the function
    UFunction* Function = nullptr;
    UK2Node_CallFunction* FunctionNode = nullptr;
    
    // Add extensive logging for debugging
    UE_LOG(LogTemp, Display, TEXT("Looking for function '%s' in target '%s'"), 
           *FunctionName, Target.IsEmpty() ? TEXT("Blueprint") : *Target);
    
    // Check if we have a target class specified
    if (!Target.IsEmpty())
    {
        // Try to find the target class
        UClass* TargetClass = nullptr;
        
        // First try without a prefix
        TargetClass = FindObject<UClass>(ANY_PACKAGE, *Target);
        UE_LOG(LogTemp, Display, TEXT("Tried to find class '%s': %s"), 
               *Target, TargetClass ? TEXT("Found") : TEXT("Not found"));
        
        // If not found, try with U prefix (common convention for UE classes)
        if (!TargetClass && !Target.StartsWith(TEXT("U")))
        {
            FString TargetWithPrefix = FString(TEXT("U")) + Target;
            TargetClass = FindObject<UClass>(ANY_PACKAGE, *TargetWithPrefix);
            UE_LOG(LogTemp, Display, TEXT("Tried to find class '%s': %s"), 
                   *TargetWithPrefix, TargetClass ? TEXT("Found") : TEXT("Not found"));
        }
        
        // If still not found, try with common component names
        if (!TargetClass)
        {
            // Try some common component class names
            TArray<FString> PossibleClassNames;
            PossibleClassNames.Add(FString(TEXT("U")) + Target + TEXT("Component"));
            PossibleClassNames.Add(Target + TEXT("Component"));
            
            for (const FString& ClassName : PossibleClassNames)
            {
                TargetClass = FindObject<UClass>(ANY_PACKAGE, *ClassName);
                if (TargetClass)
                {
                    UE_LOG(LogTemp, Display, TEXT("Found class using alternative name '%s'"), *ClassName);
                    break;
                }
            }
        }
        
        // Blueprint classes: "BP_MalePlayer" is the asset; the UClass is "BP_MalePlayer_C".
        // Resolve the asset and use its generated class so custom events and Blueprint
        // functions can be called cross-Blueprint. (2026-12-06)
        if (!TargetClass)
        {
            UObject* FoundAsset = FUnrealMCPCommonUtils::FindAssetByNameOrPath(Target, nullptr);
            if (UBlueprint* AsBlueprint = Cast<UBlueprint>(FoundAsset))
            {
                TargetClass = AsBlueprint->GeneratedClass;
            }
            else if (UClass* AsClass = Cast<UClass>(FoundAsset))
            {
                TargetClass = AsClass;
            }

            if (!TargetClass && !Target.EndsWith(TEXT("_C")))
            {
                UObject* FoundGenerated = FUnrealMCPCommonUtils::FindAssetByNameOrPath(Target + TEXT("_C"), nullptr);
                TargetClass = Cast<UClass>(FoundGenerated);
            }

            UE_LOG(LogTemp, Display, TEXT("Blueprint class lookup for '%s': %s"),
                   *Target, TargetClass ? TEXT("Found") : TEXT("Not found"));
        }

        // Special case handling for common classes like UGameplayStatics
        if (!TargetClass && Target == TEXT("UGameplayStatics"))
        {
            // For UGameplayStatics, use a direct reference to known class
            TargetClass = FindObject<UClass>(ANY_PACKAGE, TEXT("UGameplayStatics"));
            if (!TargetClass)
            {
                // Try loading it from its known package
                TargetClass = LoadObject<UClass>(nullptr, TEXT("/Script/Engine.GameplayStatics"));
                UE_LOG(LogTemp, Display, TEXT("Explicitly loading GameplayStatics: %s"), 
                       TargetClass ? TEXT("Success") : TEXT("Failed"));
            }
        }
        
        // If we found a target class, look for the function there
        if (TargetClass)
        {
            UE_LOG(LogTemp, Display, TEXT("Looking for function '%s' in class '%s'"), 
                   *FunctionName, *TargetClass->GetName());
                   
            // First try exact name
            Function = TargetClass->FindFunctionByName(*FunctionName);
            
            // If not found, try class hierarchy
            UClass* CurrentClass = TargetClass;
            while (!Function && CurrentClass)
            {
                UE_LOG(LogTemp, Display, TEXT("Searching in class: %s"), *CurrentClass->GetName());
                
                // Try exact match
                Function = CurrentClass->FindFunctionByName(*FunctionName);
                
                // Try case-insensitive match
                if (!Function)
                {
                    for (TFieldIterator<UFunction> FuncIt(CurrentClass); FuncIt; ++FuncIt)
                    {
                        UFunction* AvailableFunc = *FuncIt;
                        UE_LOG(LogTemp, Display, TEXT("  - Available function: %s"), *AvailableFunc->GetName());
                        
                        if (AvailableFunc->GetName().Equals(FunctionName, ESearchCase::IgnoreCase))
                        {
                            UE_LOG(LogTemp, Display, TEXT("  - Found case-insensitive match: %s"), *AvailableFunc->GetName());
                            Function = AvailableFunc;
                            break;
                        }
                    }
                }
                
                // Move to parent class
                CurrentClass = CurrentClass->GetSuperClass();
            }
            
            // Special handling for known functions
            if (!Function)
            {
                if (TargetClass->GetName() == TEXT("GameplayStatics") && 
                    (FunctionName == TEXT("GetActorOfClass") || FunctionName.Equals(TEXT("GetActorOfClass"), ESearchCase::IgnoreCase)))
                {
                    UE_LOG(LogTemp, Display, TEXT("Using special case handling for GameplayStatics::GetActorOfClass"));
                    
                    // Create the function node directly
                    FunctionNode = NewObject<UK2Node_CallFunction>(EventGraph);
                    if (FunctionNode)
                    {
                        // Direct setup for known function
                        FunctionNode->FunctionReference.SetExternalMember(
                            FName(TEXT("GetActorOfClass")), 
                            TargetClass
                        );
                        
                        FunctionNode->NodePosX = NodePosition.X;
                        FunctionNode->NodePosY = NodePosition.Y;
                        EventGraph->AddNode(FunctionNode);
                        FunctionNode->CreateNewGuid();
                        FunctionNode->PostPlacedNewNode();
                        FunctionNode->AllocateDefaultPins();
                        
                        UE_LOG(LogTemp, Display, TEXT("Created GetActorOfClass node directly"));
                        
                        // List all pins
                        for (UEdGraphPin* Pin : FunctionNode->Pins)
                        {
                            UE_LOG(LogTemp, Display, TEXT("  - Pin: %s, Direction: %d, Category: %s"), 
                                   *Pin->PinName.ToString(), (int32)Pin->Direction, *Pin->PinType.PinCategory.ToString());
                        }
                    }
                }
            }
        }
    }
    
    // If we still haven't found the function, try in the blueprint's class
    if (!Function && !FunctionNode)
    {
        UE_LOG(LogTemp, Display, TEXT("Trying to find function in blueprint class"));
        Function = Blueprint->GeneratedClass->FindFunctionByName(*FunctionName);
    }
    
    // Create the function call node if we found the function
    if (Function && !FunctionNode)
    {
        FunctionNode = FUnrealMCPCommonUtils::CreateFunctionCallNode(EventGraph, Function, NodePosition);
    }
    
    if (!FunctionNode)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Function not found: %s in target %s"), *FunctionName, Target.IsEmpty() ? TEXT("Blueprint") : *Target));
    }

    // Set parameters if provided
    if (Params->HasField(TEXT("params")))
    {
        const TSharedPtr<FJsonObject>* ParamsObj;
        if (Params->TryGetObjectField(TEXT("params"), ParamsObj))
        {
            // Process parameters
            for (const TPair<FString, TSharedPtr<FJsonValue>>& Param : (*ParamsObj)->Values)
            {
                const FString& ParamName = Param.Key;
                const TSharedPtr<FJsonValue>& ParamValue = Param.Value;
                
                // Find the parameter pin
                UEdGraphPin* ParamPin = FUnrealMCPCommonUtils::FindPin(FunctionNode, ParamName, EGPD_Input);
                if (ParamPin)
                {
                    UE_LOG(LogTemp, Display, TEXT("Found parameter pin '%s' of category '%s'"), 
                           *ParamName, *ParamPin->PinType.PinCategory.ToString());
                    UE_LOG(LogTemp, Display, TEXT("  Current default value: '%s'"), *ParamPin->DefaultValue);
                    if (ParamPin->PinType.PinSubCategoryObject.IsValid())
                    {
                        UE_LOG(LogTemp, Display, TEXT("  Pin subcategory: '%s'"), 
                               *ParamPin->PinType.PinSubCategoryObject->GetName());
                    }
                    
                    // Set parameter based on type
                    if (ParamValue->Type == EJson::String)
                    {
                        FString StringVal = ParamValue->AsString();
                        UE_LOG(LogTemp, Display, TEXT("  Setting string parameter '%s' to: '%s'"), 
                               *ParamName, *StringVal);
                        
                        // Handle class reference parameters (e.g., ActorClass in GetActorOfClass)
                        if (ParamPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Class)
                        {
                            // For class references, we require the exact class name with proper prefix
                            // - Actor classes must start with 'A' (e.g., ACameraActor)
                            // - Non-actor classes must start with 'U' (e.g., UObject)
                            const FString& ClassName = StringVal;
                            
                            // TODO: This likely won't work in UE5.5+, so don't rely on it.
                            UClass* Class = FindObject<UClass>(ANY_PACKAGE, *ClassName);

                            if (!Class)
                            {
                                Class = LoadObject<UClass>(nullptr, *ClassName);
                                UE_LOG(LogUnrealMCP, Display, TEXT("FindObject<UClass> failed. Assuming soft path  path: %s"), *ClassName);
                            }
                            
                            // If not found, try with Engine module path
                            if (!Class)
                            {
                                FString EngineClassName = FString::Printf(TEXT("/Script/Engine.%s"), *ClassName);
                                Class = LoadObject<UClass>(nullptr, *EngineClassName);
                                UE_LOG(LogUnrealMCP, Display, TEXT("Trying Engine module path: %s"), *EngineClassName);
                            }
                            
                            if (!Class)
                            {
                                UE_LOG(LogUnrealMCP, Error, TEXT("Failed to find class '%s'. Make sure to use the exact class name with proper prefix (A for actors, U for non-actors)"), *ClassName);
                                return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Failed to find class '%s'"), *ClassName));
                            }

                            const UEdGraphSchema_K2* K2Schema = Cast<const UEdGraphSchema_K2>(EventGraph->GetSchema());
                            if (!K2Schema)
                            {
                                UE_LOG(LogUnrealMCP, Error, TEXT("Failed to get K2Schema"));
                                return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to get K2Schema"));
                            }

                            K2Schema->TrySetDefaultObject(*ParamPin, Class);
                            if (ParamPin->DefaultObject != Class)
                            {
                                UE_LOG(LogUnrealMCP, Error, TEXT("Failed to set class reference for pin '%s' to '%s'"), *ParamPin->PinName.ToString(), *ClassName);
                                return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Failed to set class reference for pin '%s'"), *ParamPin->PinName.ToString()));
                            }

                            UE_LOG(LogUnrealMCP, Log, TEXT("Successfully set class reference for pin '%s' to '%s'"), *ParamPin->PinName.ToString(), *ClassName);
                            continue;
                        }
                        else if (ParamPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Int)
                        {
                            // Ensure we're using an integer value (no decimal)
                            int32 IntValue = FMath::RoundToInt(ParamValue->AsNumber());
                            ParamPin->DefaultValue = FString::FromInt(IntValue);
                            UE_LOG(LogTemp, Display, TEXT("  Set integer parameter '%s' to: %d (string: '%s')"), 
                                   *ParamName, IntValue, *ParamPin->DefaultValue);
                        }
                        else if (ParamPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Float)
                        {
                            // For other numeric types
                            float FloatValue = ParamValue->AsNumber();
                            ParamPin->DefaultValue = FString::SanitizeFloat(FloatValue);
                            UE_LOG(LogTemp, Display, TEXT("  Set float parameter '%s' to: %f (string: '%s')"), 
                                   *ParamName, FloatValue, *ParamPin->DefaultValue);
                        }
                        else if (ParamPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Boolean)
                        {
                            bool BoolValue = ParamValue->AsBool();
                            ParamPin->DefaultValue = BoolValue ? TEXT("true") : TEXT("false");
                            UE_LOG(LogTemp, Display, TEXT("  Set boolean parameter '%s' to: %s"),
                                   *ParamName, *ParamPin->DefaultValue);
                        }
                        else if (ParamPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Text)
                        {
                            ParamPin->DefaultTextValue = FText::FromString(StringVal);
                            UE_LOG(LogTemp, Display, TEXT("  Set text parameter '%s' to: '%s'"),
                                   *ParamName, *StringVal);
                        }
                        else if (ParamPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Struct && ParamPin->PinType.PinSubCategoryObject == TBaseStructure<FVector>::Get())
                        {
                            // Handle array parameters - like Vector parameters
                            const TArray<TSharedPtr<FJsonValue>>* ArrayValue;
                            if (ParamValue->TryGetArray(ArrayValue))
                            {
                                // Check if this could be a vector (array of 3 numbers)
                                if (ArrayValue->Num() == 3)
                                {
                                    // Create a proper vector string: (X=0.0,Y=0.0,Z=1000.0)
                                    float X = (*ArrayValue)[0]->AsNumber();
                                    float Y = (*ArrayValue)[1]->AsNumber();
                                    float Z = (*ArrayValue)[2]->AsNumber();
                                    
                                    FString VectorString = FString::Printf(TEXT("(X=%f,Y=%f,Z=%f)"), X, Y, Z);
                                    ParamPin->DefaultValue = VectorString;
                                    
                                    UE_LOG(LogTemp, Display, TEXT("  Set vector parameter '%s' to: %s"), 
                                           *ParamName, *VectorString);
                                    UE_LOG(LogTemp, Display, TEXT("  Final pin value: '%s'"), 
                                           *ParamPin->DefaultValue);
                                }
                                else
                                {
                                    UE_LOG(LogTemp, Warning, TEXT("Array parameter type not fully supported yet"));
                                }
                            }
                        }
                        else
                        {
                            // Covers PC_String, PC_Name, and any other pin type whose default
                            // is a plain string (e.g. String/Name parameters like PrintString's
                            // InString or a custom function's Name-typed QuestID) - previously
                            // fell through unhandled, silently leaving the pin at its default.
                            ParamPin->DefaultValue = StringVal;
                            UE_LOG(LogTemp, Display, TEXT("  Set string/name parameter '%s' to: '%s'"),
                                   *ParamName, *StringVal);
                        }
                    }
                    else if (ParamValue->Type == EJson::Number)
                    {
                        // Handle integer vs float parameters correctly
                        if (ParamPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Int)
                        {
                            // Ensure we're using an integer value (no decimal)
                            int32 IntValue = FMath::RoundToInt(ParamValue->AsNumber());
                            ParamPin->DefaultValue = FString::FromInt(IntValue);
                            UE_LOG(LogTemp, Display, TEXT("  Set integer parameter '%s' to: %d (string: '%s')"), 
                                   *ParamName, IntValue, *ParamPin->DefaultValue);
                        }
                        else
                        {
                            // For other numeric types
                            float FloatValue = ParamValue->AsNumber();
                            ParamPin->DefaultValue = FString::SanitizeFloat(FloatValue);
                            UE_LOG(LogTemp, Display, TEXT("  Set float parameter '%s' to: %f (string: '%s')"), 
                                   *ParamName, FloatValue, *ParamPin->DefaultValue);
                        }
                    }
                    else if (ParamValue->Type == EJson::Boolean)
                    {
                        bool BoolValue = ParamValue->AsBool();
                        ParamPin->DefaultValue = BoolValue ? TEXT("true") : TEXT("false");
                        UE_LOG(LogTemp, Display, TEXT("  Set boolean parameter '%s' to: %s"), 
                               *ParamName, *ParamPin->DefaultValue);
                    }
                    else if (ParamValue->Type == EJson::Array)
                    {
                        UE_LOG(LogTemp, Display, TEXT("  Processing array parameter '%s'"), *ParamName);
                        // Handle array parameters - like Vector parameters
                        const TArray<TSharedPtr<FJsonValue>>* ArrayValue;
                        if (ParamValue->TryGetArray(ArrayValue))
                        {
                            // Check if this could be a vector (array of 3 numbers)
                            if (ArrayValue->Num() == 3 && 
                                (ParamPin->PinType.PinCategory == UEdGraphSchema_K2::PC_Struct) &&
                                (ParamPin->PinType.PinSubCategoryObject == TBaseStructure<FVector>::Get()))
                            {
                                // Create a proper vector string: (X=0.0,Y=0.0,Z=1000.0)
                                float X = (*ArrayValue)[0]->AsNumber();
                                float Y = (*ArrayValue)[1]->AsNumber();
                                float Z = (*ArrayValue)[2]->AsNumber();
                                
                                FString VectorString = FString::Printf(TEXT("(X=%f,Y=%f,Z=%f)"), X, Y, Z);
                                ParamPin->DefaultValue = VectorString;
                                
                                UE_LOG(LogTemp, Display, TEXT("  Set vector parameter '%s' to: %s"), 
                                       *ParamName, *VectorString);
                                UE_LOG(LogTemp, Display, TEXT("  Final pin value: '%s'"), 
                                       *ParamPin->DefaultValue);
                            }
                            else
                            {
                                UE_LOG(LogTemp, Warning, TEXT("Array parameter type not fully supported yet"));
                            }
                        }
                    }
                    // Add handling for other types as needed
                }
                else
                {
                    UE_LOG(LogTemp, Warning, TEXT("Parameter pin '%s' not found"), *ParamName);
                }
            }
        }
    }

    // Mark the blueprint as modified
    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("node_id"), FunctionNode->NodeGuid.ToString());
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleAddBlueprintVariable(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString VariableName;
    if (!Params->TryGetStringField(TEXT("variable_name"), VariableName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'variable_name' parameter"));
    }

    FString VariableType;
    if (!Params->TryGetStringField(TEXT("variable_type"), VariableType))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'variable_type' parameter"));
    }

    // Get optional parameters
    bool IsExposed = false;
    if (Params->HasField(TEXT("is_exposed")))
    {
        IsExposed = Params->GetBoolField(TEXT("is_exposed"));
    }

    // Find the blueprint
    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    // Resolve the pin type (supports primitives, built-in structs, asset-backed
    // Struct:/Enum:/Object:/Class:/SoftObject:/SoftClass:/Interface: forms, and
    // Array/Set/Map containers). See FUnrealMCPCommonUtils::ParsePinType.
    FString ContainerType;
    Params->TryGetStringField(TEXT("container_type"), ContainerType);

    FString MapValueType;
    Params->TryGetStringField(TEXT("map_value_type"), MapValueType);

    FEdGraphPinType PinType;
    FString PinTypeError;
    if (!FUnrealMCPCommonUtils::ParsePinType(VariableType, ContainerType, MapValueType, PinType, PinTypeError))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(PinTypeError);
    }

    // Create the variable
    FBlueprintEditorUtils::AddMemberVariable(Blueprint, FName(*VariableName), PinType);

    // Set variable properties
    FBPVariableDescription* NewVar = nullptr;
    for (FBPVariableDescription& Variable : Blueprint->NewVariables)
    {
        if (Variable.VarName == FName(*VariableName))
        {
            NewVar = &Variable;
            break;
        }
    }

    if (NewVar)
    {
        // Set exposure in editor
        if (IsExposed)
        {
            NewVar->PropertyFlags |= CPF_Edit;
        }
    }

    // Optional literal default value (same string form the editor stores).
    FString DefaultValue;
    if (NewVar && Params->TryGetStringField(TEXT("default_value"), DefaultValue))
    {
        NewVar->DefaultValue = DefaultValue;
    }

    // Mark the blueprint as modified
    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("variable_name"), VariableName);
    ResultObj->SetStringField(TEXT("variable_type"), VariableType);
    ResultObj->SetStringField(TEXT("pin_category"), PinType.PinCategory.ToString());
    ResultObj->SetStringField(TEXT("pin_sub_category"), PinType.PinSubCategory.ToString());
    ResultObj->SetStringField(TEXT("pin_sub_category_object"),
        PinType.PinSubCategoryObject.IsValid() ? PinType.PinSubCategoryObject->GetName() : TEXT(""));
    ResultObj->SetStringField(TEXT("container"),
        PinType.ContainerType == EPinContainerType::Array ? TEXT("Array") :
        PinType.ContainerType == EPinContainerType::Set   ? TEXT("Set")   :
        PinType.ContainerType == EPinContainerType::Map   ? TEXT("Map")   : TEXT("None"));
    ResultObj->SetBoolField(TEXT("created"), NewVar != nullptr);
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleAddBlueprintInputActionNode(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString ActionName;
    if (!Params->TryGetStringField(TEXT("action_name"), ActionName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'action_name' parameter"));
    }

    // Get position parameters (optional)
    FVector2D NodePosition(0.0f, 0.0f);
    if (Params->HasField(TEXT("node_position")))
    {
        NodePosition = FUnrealMCPCommonUtils::GetVector2DFromJson(Params, TEXT("node_position"));
    }

    // Find the blueprint
    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    // Get the event graph
    UEdGraph* EventGraph = FUnrealMCPCommonUtils::FindOrCreateEventGraph(Blueprint);
    if (!EventGraph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to get event graph"));
    }

    // Create the input action node
    UK2Node_InputAction* InputActionNode = FUnrealMCPCommonUtils::CreateInputActionNode(EventGraph, ActionName, NodePosition);
    if (!InputActionNode)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create input action node"));
    }

    // Mark the blueprint as modified
    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("node_id"), InputActionNode->NodeGuid.ToString());
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleAddBlueprintSelfReference(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    // Get position parameters (optional)
    FVector2D NodePosition(0.0f, 0.0f);
    if (Params->HasField(TEXT("node_position")))
    {
        NodePosition = FUnrealMCPCommonUtils::GetVector2DFromJson(Params, TEXT("node_position"));
    }

    // Find the blueprint
    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    // Get the target graph (defaults to the event graph; pass graph_name to target a custom function graph)
    FString GraphName;
    Params->TryGetStringField(TEXT("graph_name"), GraphName);
    UEdGraph* EventGraph = FUnrealMCPCommonUtils::FindGraph(Blueprint, GraphName);
    if (!EventGraph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Graph not found: %s"), *GraphName));
    }

    // Create the self node
    UK2Node_Self* SelfNode = FUnrealMCPCommonUtils::CreateSelfReferenceNode(EventGraph, NodePosition);
    if (!SelfNode)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create self node"));
    }

    // Mark the blueprint as modified
    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("node_id"), SelfNode->NodeGuid.ToString());
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleAddBlueprintBranchNode(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    // Get position parameters (optional)
    FVector2D NodePosition(0.0f, 0.0f);
    if (Params->HasField(TEXT("node_position")))
    {
        NodePosition = FUnrealMCPCommonUtils::GetVector2DFromJson(Params, TEXT("node_position"));
    }

    // Find the blueprint
    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    // Get the target graph (defaults to the event graph; pass graph_name to target a custom function graph)
    FString GraphName;
    Params->TryGetStringField(TEXT("graph_name"), GraphName);
    UEdGraph* TargetGraph = FUnrealMCPCommonUtils::FindGraph(Blueprint, GraphName);
    if (!TargetGraph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Graph not found: %s"), *GraphName));
    }

    // Create the branch (if/then/else) node
    UK2Node_IfThenElse* BranchNode = FUnrealMCPCommonUtils::CreateBranchNode(TargetGraph, NodePosition);
    if (!BranchNode)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create branch node"));
    }

    // Mark the blueprint as modified
    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("node_id"), BranchNode->NodeGuid.ToString());
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleAddBlueprintSequenceNode(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    // Get position parameters (optional)
    FVector2D NodePosition(0.0f, 0.0f);
    if (Params->HasField(TEXT("node_position")))
    {
        NodePosition = FUnrealMCPCommonUtils::GetVector2DFromJson(Params, TEXT("node_position"));
    }

    // Get number of output pins (optional, default 2, minimum 2)
    int32 NumOutputs = 2;
    if (Params->HasField(TEXT("num_outputs")))
    {
        NumOutputs = FMath::Max(2, (int32)Params->GetNumberField(TEXT("num_outputs")));
    }

    // Find the blueprint
    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    // Get the target graph (defaults to the event graph; pass graph_name to target a custom function graph)
    FString GraphName;
    Params->TryGetStringField(TEXT("graph_name"), GraphName);
    UEdGraph* TargetGraph = FUnrealMCPCommonUtils::FindGraph(Blueprint, GraphName);
    if (!TargetGraph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Graph not found: %s"), *GraphName));
    }

    // Create the sequence node
    UK2Node_ExecutionSequence* SequenceNode = FUnrealMCPCommonUtils::CreateSequenceNode(TargetGraph, NodePosition, NumOutputs);
    if (!SequenceNode)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create sequence node"));
    }

    // Mark the blueprint as modified
    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("node_id"), SequenceNode->NodeGuid.ToString());
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleFindBlueprintNodes(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString NodeType;
    if (!Params->TryGetStringField(TEXT("node_type"), NodeType))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'node_type' parameter"));
    }

    // Find the blueprint
    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    // Get the target graph (defaults to the event graph; pass graph_name to target a custom function graph, e.g. "Enable")
    FString GraphName;
    Params->TryGetStringField(TEXT("graph_name"), GraphName);
    UEdGraph* EventGraph = FUnrealMCPCommonUtils::FindGraph(Blueprint, GraphName);
    if (!EventGraph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Graph not found: %s"), *GraphName));
    }

    // Create a JSON array for the node GUIDs
    TArray<TSharedPtr<FJsonValue>> NodeGuidArray;

    // Filter nodes by the exact requested type
    if (NodeType == TEXT("Event"))
    {
        FString EventName;
        if (!Params->TryGetStringField(TEXT("event_name"), EventName))
        {
            return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'event_name' parameter for Event node search"));
        }

        // Look for nodes with exact event name (e.g., ReceiveBeginPlay)
        for (UEdGraphNode* Node : EventGraph->Nodes)
        {
            UK2Node_Event* EventNode = Cast<UK2Node_Event>(Node);
            if (EventNode && EventNode->EventReference.GetMemberName() == FName(*EventName))
            {
                UE_LOG(LogTemp, Display, TEXT("Found event node with name %s: %s"), *EventName, *EventNode->NodeGuid.ToString());
                NodeGuidArray.Add(MakeShared<FJsonValueString>(EventNode->NodeGuid.ToString()));
            }
        }

        TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
        ResultObj->SetArrayField(TEXT("node_guids"), NodeGuidArray);
        return ResultObj;
    }
    else if (NodeType == TEXT("All"))
    {
        // Read-only dump of every node in the graph, including class, title, and full pin/connection info,
        // so callers can inspect existing logic (e.g. inside a custom function) before editing it.
        TArray<TSharedPtr<FJsonValue>> NodesArray;
        for (UEdGraphNode* Node : EventGraph->Nodes)
        {
            if (!Node)
            {
                continue;
            }

            TSharedPtr<FJsonObject> NodeObj = MakeShared<FJsonObject>();
            NodeObj->SetStringField(TEXT("node_id"), Node->NodeGuid.ToString());
            NodeObj->SetStringField(TEXT("class"), Node->GetClass()->GetName());

            // Avoid GetNodeTitle() here: it can pull in Slate/Editor-style text formatting that isn't
            // safe to run on this background socket thread and was observed to hang the whole request.
            // For K2Node_CallFunction we can cheaply surface which UFunction is being called instead.
            if (UK2Node_CallFunction* CallFunctionNode = Cast<UK2Node_CallFunction>(Node))
            {
                if (UFunction* TargetFunction = CallFunctionNode->GetTargetFunction())
                {
                    NodeObj->SetStringField(TEXT("function_name"), TargetFunction->GetName());
                }
                else
                {
                    NodeObj->SetStringField(TEXT("function_name"), CallFunctionNode->FunctionReference.GetMemberName().ToString());
                }
            }
            else if (UK2Node_VariableGet* VarGetNode = Cast<UK2Node_VariableGet>(Node))
            {
                NodeObj->SetStringField(TEXT("variable_name"), VarGetNode->VariableReference.GetMemberName().ToString());
            }
            else if (UK2Node_VariableSet* VarSetNode = Cast<UK2Node_VariableSet>(Node))
            {
                NodeObj->SetStringField(TEXT("variable_name"), VarSetNode->VariableReference.GetMemberName().ToString());
            }
            else if (UK2Node_Event* EventNode = Cast<UK2Node_Event>(Node))
            {
                NodeObj->SetStringField(TEXT("event_name"), EventNode->EventReference.GetMemberName().ToString());
            }

            NodeObj->SetNumberField(TEXT("pos_x"), Node->NodePosX);
            NodeObj->SetNumberField(TEXT("pos_y"), Node->NodePosY);

            TArray<TSharedPtr<FJsonValue>> PinsArray;
            for (UEdGraphPin* Pin : Node->Pins)
            {
                if (!Pin)
                {
                    continue;
                }

                TSharedPtr<FJsonObject> PinObj = MakeShared<FJsonObject>();
                PinObj->SetStringField(TEXT("name"), Pin->PinName.ToString());
                PinObj->SetStringField(TEXT("direction"), Pin->Direction == EGPD_Input ? TEXT("Input") : TEXT("Output"));
                PinObj->SetStringField(TEXT("category"), Pin->PinType.PinCategory.ToString());
                if (Pin->DefaultObject)
                {
                    // Object/Class pins (e.g. CreateWidget's Class, GetComponentByClass's ComponentClass)
                    // store their literal in DefaultObject, not DefaultValue - DefaultValue stays empty for these.
                    PinObj->SetStringField(TEXT("default_value"), Pin->DefaultObject->GetPathName());
                }
                else
                {
                    PinObj->SetStringField(TEXT("default_value"), Pin->DefaultValue);
                }

                TArray<TSharedPtr<FJsonValue>> LinksArray;
                for (UEdGraphPin* Linked : Pin->LinkedTo)
                {
                    if (!Linked || !Linked->GetOwningNode())
                    {
                        continue;
                    }
                    TSharedPtr<FJsonObject> LinkObj = MakeShared<FJsonObject>();
                    LinkObj->SetStringField(TEXT("node_id"), Linked->GetOwningNode()->NodeGuid.ToString());
                    LinkObj->SetStringField(TEXT("pin_name"), Linked->PinName.ToString());
                    LinksArray.Add(MakeShared<FJsonValueObject>(LinkObj));
                }
                PinObj->SetArrayField(TEXT("linked_to"), LinksArray);

                PinsArray.Add(MakeShared<FJsonValueObject>(PinObj));
            }
            NodeObj->SetArrayField(TEXT("pins"), PinsArray);

            NodesArray.Add(MakeShared<FJsonValueObject>(NodeObj));
        }

        TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
        ResultObj->SetArrayField(TEXT("nodes"), NodesArray);
        return ResultObj;
    }

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetArrayField(TEXT("node_guids"), NodeGuidArray);

    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleListBlueprintGraphs(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    TArray<TSharedPtr<FJsonValue>> EventGraphNames;
    for (UEdGraph* Graph : Blueprint->UbergraphPages)
    {
        if (Graph)
        {
            EventGraphNames.Add(MakeShared<FJsonValueString>(Graph->GetName()));
        }
    }

    TArray<TSharedPtr<FJsonValue>> FunctionGraphNames;
    for (UEdGraph* Graph : Blueprint->FunctionGraphs)
    {
        if (Graph)
        {
            FunctionGraphNames.Add(MakeShared<FJsonValueString>(Graph->GetName()));
        }
    }

    // Collapsed/composite ("folded") sub-graphs are nested inside event/function graphs and
    // aren't otherwise discoverable. Surface their names too so callers know what to pass as
    // graph_name to find_blueprint_nodes etc. instead of guessing.
    TArray<UEdGraph*> NestedGraphs;
    for (UEdGraph* Graph : Blueprint->UbergraphPages)
    {
        FUnrealMCPCommonUtils::GatherNestedGraphs(Graph, NestedGraphs);
    }
    for (UEdGraph* Graph : Blueprint->FunctionGraphs)
    {
        FUnrealMCPCommonUtils::GatherNestedGraphs(Graph, NestedGraphs);
    }

    TArray<TSharedPtr<FJsonValue>> CompositeGraphNames;
    for (UEdGraph* Nested : NestedGraphs)
    {
        if (Nested)
        {
            CompositeGraphNames.Add(MakeShared<FJsonValueString>(Nested->GetName()));
        }
    }

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetArrayField(TEXT("event_graphs"), EventGraphNames);
    ResultObj->SetArrayField(TEXT("function_graphs"), FunctionGraphNames);
    ResultObj->SetArrayField(TEXT("composite_graphs"), CompositeGraphNames);
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleAddBlueprintVariableGetNode(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString VariableName;
    if (!Params->TryGetStringField(TEXT("variable_name"), VariableName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'variable_name' parameter"));
    }

    FString GraphName;
    Params->TryGetStringField(TEXT("graph_name"), GraphName);

    FString OwnerBlueprintName;
    Params->TryGetStringField(TEXT("owner_blueprint"), OwnerBlueprintName);

    FVector2D NodePosition(0.0f, 0.0f);
    if (Params->HasField(TEXT("node_position")))
    {
        NodePosition = FUnrealMCPCommonUtils::GetVector2DFromJson(Params, TEXT("node_position"));
    }

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    UEdGraph* TargetGraph = FUnrealMCPCommonUtils::FindGraph(Blueprint, GraphName);
    if (!TargetGraph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Graph not found: %s"), *GraphName));
    }

    UClass* OwnerClass = nullptr;
    if (!OwnerBlueprintName.IsEmpty())
    {
        UBlueprint* OwnerBlueprint = FUnrealMCPCommonUtils::FindBlueprint(OwnerBlueprintName);
        if (!OwnerBlueprint || !OwnerBlueprint->GeneratedClass)
        {
            return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Owner blueprint not found: %s"), *OwnerBlueprintName));
        }
        OwnerClass = OwnerBlueprint->GeneratedClass;
    }

    UK2Node_VariableGet* Node = FUnrealMCPCommonUtils::CreateVariableGetNode(TargetGraph, Blueprint, VariableName, NodePosition, OwnerClass);
    if (!Node)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Variable not found: %s"), *VariableName));
    }

    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("node_id"), Node->NodeGuid.ToString());
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleAddBlueprintVariableSetNode(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString VariableName;
    if (!Params->TryGetStringField(TEXT("variable_name"), VariableName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'variable_name' parameter"));
    }

    FString GraphName;
    Params->TryGetStringField(TEXT("graph_name"), GraphName);

    FString OwnerBlueprintName;
    Params->TryGetStringField(TEXT("owner_blueprint"), OwnerBlueprintName);

    FVector2D NodePosition(0.0f, 0.0f);
    if (Params->HasField(TEXT("node_position")))
    {
        NodePosition = FUnrealMCPCommonUtils::GetVector2DFromJson(Params, TEXT("node_position"));
    }

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    UEdGraph* TargetGraph = FUnrealMCPCommonUtils::FindGraph(Blueprint, GraphName);
    if (!TargetGraph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Graph not found: %s"), *GraphName));
    }

    UClass* OwnerClass = nullptr;
    if (!OwnerBlueprintName.IsEmpty())
    {
        UBlueprint* OwnerBlueprint = FUnrealMCPCommonUtils::FindBlueprint(OwnerBlueprintName);
        if (!OwnerBlueprint || !OwnerBlueprint->GeneratedClass)
        {
            return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Owner blueprint not found: %s"), *OwnerBlueprintName));
        }
        OwnerClass = OwnerBlueprint->GeneratedClass;
    }

    UK2Node_VariableSet* Node = FUnrealMCPCommonUtils::CreateVariableSetNode(TargetGraph, Blueprint, VariableName, NodePosition, OwnerClass);
    if (!Node)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Variable not found: %s"), *VariableName));
    }

    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("node_id"), Node->NodeGuid.ToString());
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleBreakBlueprintPinLinks(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString NodeId;
    if (!Params->TryGetStringField(TEXT("node_id"), NodeId))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'node_id' parameter"));
    }

    FString PinName;
    if (!Params->TryGetStringField(TEXT("pin_name"), PinName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'pin_name' parameter"));
    }

    FString GraphName;
    Params->TryGetStringField(TEXT("graph_name"), GraphName);

    FString DirectionStr;
    Params->TryGetStringField(TEXT("direction"), DirectionStr);
    EEdGraphPinDirection Direction = EGPD_MAX;
    if (DirectionStr.Equals(TEXT("Input"), ESearchCase::IgnoreCase))
    {
        Direction = EGPD_Input;
    }
    else if (DirectionStr.Equals(TEXT("Output"), ESearchCase::IgnoreCase))
    {
        Direction = EGPD_Output;
    }

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    UEdGraph* TargetGraph = FUnrealMCPCommonUtils::FindGraph(Blueprint, GraphName);
    if (!TargetGraph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Graph not found: %s"), *GraphName));
    }

    UEdGraphNode* Node = nullptr;
    for (UEdGraphNode* Candidate : TargetGraph->Nodes)
    {
        if (Candidate && Candidate->NodeGuid.ToString() == NodeId)
        {
            Node = Candidate;
            break;
        }
    }

    if (!Node)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Node not found: %s"), *NodeId));
    }

    UEdGraphPin* Pin = FUnrealMCPCommonUtils::FindPin(Node, PinName, Direction);
    if (!Pin)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Pin not found: %s"), *PinName));
    }

    Pin->BreakAllPinLinks(true);
    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetBoolField(TEXT("success"), true);
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleSetBlueprintPinDefault(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString NodeId;
    if (!Params->TryGetStringField(TEXT("node_id"), NodeId))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'node_id' parameter"));
    }

    FString PinName;
    if (!Params->TryGetStringField(TEXT("pin_name"), PinName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'pin_name' parameter"));
    }

    FString Value;
    if (!Params->TryGetStringField(TEXT("value"), Value))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'value' parameter"));
    }

    FString GraphName;
    Params->TryGetStringField(TEXT("graph_name"), GraphName);

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    UEdGraph* TargetGraph = FUnrealMCPCommonUtils::FindGraph(Blueprint, GraphName);
    if (!TargetGraph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Graph not found: %s"), *GraphName));
    }

    UEdGraphNode* Node = nullptr;
    for (UEdGraphNode* Candidate : TargetGraph->Nodes)
    {
        if (Candidate && Candidate->NodeGuid.ToString() == NodeId)
        {
            Node = Candidate;
            break;
        }
    }

    if (!Node)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Node not found: %s"), *NodeId));
    }

    // Only input pins carry a literal - an output pin's default is never read.
    UEdGraphPin* Pin = FUnrealMCPCommonUtils::FindPin(Node, PinName, EGPD_Input);
    if (!Pin)
    {
        FString InputPinNames;
        for (UEdGraphPin* Candidate : Node->Pins)
        {
            if (Candidate && Candidate->Direction == EGPD_Input)
            {
                if (!InputPinNames.IsEmpty())
                {
                    InputPinNames += TEXT(", ");
                }
                InputPinNames += Candidate->PinName.ToString();
            }
        }

        if (InputPinNames.IsEmpty())
        {
            InputPinNames = TEXT("(none)");
        }

        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(
            TEXT("Input pin '%s' not found on node %s. Input pins on this node: %s"),
            *PinName, *NodeId, *InputPinNames));
    }

    if (Pin->PinType.PinCategory == UEdGraphSchema_K2::PC_Exec)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(
            TEXT("Pin '%s' is an execution pin and has no default value."), *PinName));
    }

    // A connected pin takes its value from the wire and ignores the literal behind it,
    // so writing one here would report success and change nothing observable.
    if (Pin->LinkedTo.Num() > 0)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(
            TEXT("Pin '%s' is connected (%d link(s)), so its default value would be ignored. ")
            TEXT("Call break_blueprint_pin_links on this pin first if you want a literal instead."),
            *PinName, Pin->LinkedTo.Num()));
    }

    const UEdGraphSchema_K2* K2Schema = Cast<const UEdGraphSchema_K2>(TargetGraph->GetSchema());
    if (!K2Schema)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to get the K2 schema for the target graph"));
    }

    const FName PinCategory = Pin->PinType.PinCategory;
    const bool bIsObjectLike =
        PinCategory == UEdGraphSchema_K2::PC_Object ||
        PinCategory == UEdGraphSchema_K2::PC_Class ||
        PinCategory == UEdGraphSchema_K2::PC_SoftObject ||
        PinCategory == UEdGraphSchema_K2::PC_SoftClass ||
        PinCategory == UEdGraphSchema_K2::PC_Interface;

    // Resolve everything that can fail before touching the node, so a bad request
    // leaves no half-applied transaction behind.
    UObject* NewDefaultObject = nullptr;
    if (bIsObjectLike && !Value.IsEmpty() && !Value.Equals(TEXT("None"), ESearchCase::IgnoreCase))
    {
        const bool bWantsClass =
            PinCategory == UEdGraphSchema_K2::PC_Class || PinCategory == UEdGraphSchema_K2::PC_SoftClass;

        if (bWantsClass)
        {
            UClass* FoundClass = UClass::TryFindTypeSlow<UClass>(Value);
            if (!FoundClass)
            {
                FoundClass = LoadObject<UClass>(nullptr, *Value);
            }
            if (!FoundClass)
            {
                if (UBlueprint* ValueBlueprint = Cast<UBlueprint>(
                        FUnrealMCPCommonUtils::FindAssetByNameOrPath(Value, UBlueprint::StaticClass())))
                {
                    FoundClass = ValueBlueprint->GeneratedClass;
                }
            }
            NewDefaultObject = FoundClass;
        }
        else
        {
            NewDefaultObject = FUnrealMCPCommonUtils::FindAssetByNameOrPath(
                Value, Cast<UClass>(Pin->PinType.PinSubCategoryObject.Get()));
        }

        if (!NewDefaultObject)
        {
            return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(
                TEXT("Pin '%s' takes an object reference, but '%s' could not be resolved. ")
                TEXT("Pass a full object path or the exact asset name."),
                *PinName, *Value));
        }
    }

    if (!bIsObjectLike && PinCategory != UEdGraphSchema_K2::PC_Text)
    {
        // Validate first, so a bad literal comes back as an explanation instead of as a
        // pin that quietly kept its old value: TrySetDefaultValue below drops anything
        // the schema rejects without saying so. Convert the string the same way it does
        // before validating, or well-formed values would be refused here.
        FString ConvertedValue;
        TObjectPtr<UObject> ConvertedObject = nullptr;
        FText ConvertedText;
        K2Schema->GetPinDefaultValuesFromString(Pin->PinType, Pin->GetOwningNodeUnchecked(), Value,
                                                ConvertedValue, ConvertedObject, ConvertedText,
                                                /*bPreserveTextIdentity*/ false);

        const FString ValidationError = K2Schema->IsPinDefaultValid(Pin, ConvertedValue, ConvertedObject, ConvertedText);
        if (!ValidationError.IsEmpty())
        {
            return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(
                TEXT("'%s' is not a valid default for pin '%s': %s"), *Value, *PinName, *ValidationError));
        }
    }

    Node->Modify();
    Pin->Modify();

    if (bIsObjectLike)
    {
        // Object and class pins keep their literal in DefaultObject - DefaultValue stays
        // empty for them, which is why find_blueprint_nodes reports DefaultObject's path.
        K2Schema->TrySetDefaultObject(*Pin, NewDefaultObject);

        if (Pin->DefaultObject != NewDefaultObject)
        {
            return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(
                TEXT("The editor refused '%s' as the default for pin '%s' - wrong type for this pin?"),
                *Value, *PinName));
        }
    }
    else if (PinCategory == UEdGraphSchema_K2::PC_Text)
    {
        K2Schema->TrySetDefaultText(*Pin, FText::FromString(Value));
    }
    else
    {
        K2Schema->TrySetDefaultValue(*Pin, Value);
    }

    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

    // Refresh an already-open graph editor tab so the new literal shows immediately.
    TargetGraph->NotifyGraphChanged();

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetBoolField(TEXT("success"), true);
    ResultObj->SetStringField(TEXT("node_id"), NodeId);
    ResultObj->SetStringField(TEXT("pin_name"), Pin->PinName.ToString());
    ResultObj->SetStringField(TEXT("pin_category"), PinCategory.ToString());
    // Echo what actually landed on the pin: the schema normalises some literals
    // (float formatting, enum casing), so this is not always the string that was sent.
    ResultObj->SetStringField(TEXT("default_value"),
        Pin->DefaultObject ? Pin->DefaultObject->GetPathName() : Pin->DefaultValue);
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleDeleteBlueprintNode(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString NodeId;
    if (!Params->TryGetStringField(TEXT("node_id"), NodeId))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'node_id' parameter"));
    }

    FString GraphName;
    Params->TryGetStringField(TEXT("graph_name"), GraphName);

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    UEdGraph* TargetGraph = FUnrealMCPCommonUtils::FindGraph(Blueprint, GraphName);
    if (!TargetGraph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Graph not found: %s"), *GraphName));
    }

    UEdGraphNode* Node = nullptr;
    for (UEdGraphNode* Candidate : TargetGraph->Nodes)
    {
        if (Candidate && Candidate->NodeGuid.ToString() == NodeId)
        {
            Node = Candidate;
            break;
        }
    }

    if (!Node)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Node not found: %s"), *NodeId));
    }

    FBlueprintEditorUtils::RemoveNode(Blueprint, Node, true);
    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetBoolField(TEXT("success"), true);
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleSetBlueprintNodePosition(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString NodeId;
    if (!Params->TryGetStringField(TEXT("node_id"), NodeId))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'node_id' parameter"));
    }

    if (!Params->HasField(TEXT("node_position")))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'node_position' parameter"));
    }
    FVector2D NodePosition = FUnrealMCPCommonUtils::GetVector2DFromJson(Params, TEXT("node_position"));

    FString GraphName;
    Params->TryGetStringField(TEXT("graph_name"), GraphName);

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    UEdGraph* TargetGraph = FUnrealMCPCommonUtils::FindGraph(Blueprint, GraphName);
    if (!TargetGraph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Graph not found: %s"), *GraphName));
    }

    UEdGraphNode* Node = nullptr;
    for (UEdGraphNode* Candidate : TargetGraph->Nodes)
    {
        if (Candidate && Candidate->NodeGuid.ToString() == NodeId)
        {
            Node = Candidate;
            break;
        }
    }

    if (!Node)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Node not found: %s"), *NodeId));
    }

    Node->Modify();
    Node->NodePosX = NodePosition.X;
    Node->NodePosY = NodePosition.Y;

    // Refresh any already-open graph editor tab so the reposition is visible immediately
    // instead of only after the next manual click into the graph.
    TargetGraph->NotifyGraphChanged();

    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("node_id"), Node->NodeGuid.ToString());
    ResultObj->SetNumberField(TEXT("pos_x"), Node->NodePosX);
    ResultObj->SetNumberField(TEXT("pos_y"), Node->NodePosY);
    return ResultObj;
}
// ---------------------------------------------------------------------------
// delete_blueprint_variable / create_blueprint_function (added 2026-12-06)
// ---------------------------------------------------------------------------

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleDeleteBlueprintVariable(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString VariableName;
    if (!Params->TryGetStringField(TEXT("variable_name"), VariableName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'variable_name' parameter"));
    }

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    const FName VarName(*VariableName);
    if (FBlueprintEditorUtils::FindNewVariableIndex(Blueprint, VarName) == INDEX_NONE)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(
            FString::Printf(TEXT("Variable not found on %s: %s"), *BlueprintName, *VariableName));
    }

    // Count the Get/Set nodes that reference this variable. Removing the variable
    // leaves them behind as error nodes, exactly as deleting it in the editor does,
    // so report the number back instead of silently orphaning them.
    int32 ReferencingNodeCount = 0;
    TArray<UEdGraph*> AllGraphs;
    Blueprint->GetAllGraphs(AllGraphs);
    for (UEdGraph* Graph : AllGraphs)
    {
        if (!Graph)
        {
            continue;
        }
        for (UEdGraphNode* Node : Graph->Nodes)
        {
            if (UK2Node_Variable* VarNode = Cast<UK2Node_Variable>(Node))
            {
                if (VarNode->VariableReference.GetMemberName() == VarName)
                {
                    ++ReferencingNodeCount;
                }
            }
        }
    }

    FBlueprintEditorUtils::RemoveMemberVariable(Blueprint, VarName);
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("blueprint_name"), BlueprintName);
    ResultObj->SetStringField(TEXT("variable_name"), VariableName);
    ResultObj->SetNumberField(TEXT("orphaned_node_count"), ReferencingNodeCount);
    ResultObj->SetBoolField(TEXT("deleted"), true);
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleCreateBlueprintFunction(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString FunctionName;
    if (!Params->TryGetStringField(TEXT("function_name"), FunctionName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'function_name' parameter"));
    }

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    const FName GraphName(*FunctionName);
    for (UEdGraph* Existing : Blueprint->FunctionGraphs)
    {
        if (Existing && Existing->GetFName() == GraphName)
        {
            return FUnrealMCPCommonUtils::CreateErrorResponse(
                FString::Printf(TEXT("Function already exists on %s: %s"), *BlueprintName, *FunctionName));
        }
    }

    UEdGraph* NewGraph = FBlueprintEditorUtils::CreateNewGraph(
        Blueprint, GraphName, UEdGraph::StaticClass(), UEdGraphSchema_K2::StaticClass());
    if (!NewGraph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create function graph"));
    }

    FBlueprintEditorUtils::AddFunctionGraph<UClass>(Blueprint, NewGraph, /*bIsUserCreated=*/ true, (UClass*)nullptr);

    TArray<UK2Node_FunctionEntry*> EntryNodes;
    NewGraph->GetNodesOfClass(EntryNodes);
    if (EntryNodes.Num() == 0)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Function graph has no entry node"));
    }
    UK2Node_FunctionEntry* EntryNode = EntryNodes[0];

    TArray<FString> AddedInputs;
    TArray<FString> AddedOutputs;

    // Inputs become output pins on the entry node.
    const TArray<TSharedPtr<FJsonValue>>* InputsArray = nullptr;
    if (Params->TryGetArrayField(TEXT("inputs"), InputsArray) && InputsArray)
    {
        for (const TSharedPtr<FJsonValue>& Value : *InputsArray)
        {
            const TSharedPtr<FJsonObject>* ParamObj = nullptr;
            if (!Value.IsValid() || !Value->TryGetObject(ParamObj) || !ParamObj)
            {
                return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Each entry of 'inputs' must be an object with 'name' and 'type'"));
            }

            FString ParamName;
            FString ParamType;
            if (!(*ParamObj)->TryGetStringField(TEXT("name"), ParamName) || !(*ParamObj)->TryGetStringField(TEXT("type"), ParamType))
            {
                return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Each entry of 'inputs' needs 'name' and 'type'"));
            }

            FString ContainerType;
            (*ParamObj)->TryGetStringField(TEXT("container_type"), ContainerType);
            FString MapValueType;
            (*ParamObj)->TryGetStringField(TEXT("map_value_type"), MapValueType);

            FEdGraphPinType PinType;
            FString PinTypeError;
            if (!FUnrealMCPCommonUtils::ParsePinType(ParamType, ContainerType, MapValueType, PinType, PinTypeError))
            {
                return FUnrealMCPCommonUtils::CreateErrorResponse(
                    FString::Printf(TEXT("Input '%s': %s"), *ParamName, *PinTypeError));
            }

            if (!EntryNode->CreateUserDefinedPin(FName(*ParamName), PinType, EGPD_Output))
            {
                return FUnrealMCPCommonUtils::CreateErrorResponse(
                    FString::Printf(TEXT("Failed to add input pin: %s"), *ParamName));
            }
            AddedInputs.Add(ParamName);
        }
    }

    // Outputs need a result node; they become input pins on it.
    const TArray<TSharedPtr<FJsonValue>>* OutputsArray = nullptr;
    if (Params->TryGetArrayField(TEXT("outputs"), OutputsArray) && OutputsArray && OutputsArray->Num() > 0)
    {
        UK2Node_FunctionResult* ResultNode = nullptr;
        TArray<UK2Node_FunctionResult*> ResultNodes;
        NewGraph->GetNodesOfClass(ResultNodes);
        if (ResultNodes.Num() > 0)
        {
            ResultNode = ResultNodes[0];
        }
        else
        {
            ResultNode = NewObject<UK2Node_FunctionResult>(NewGraph);
            ResultNode->FunctionReference = EntryNode->FunctionReference;
            ResultNode->NodePosX = EntryNode->NodePosX + 400;
            ResultNode->NodePosY = EntryNode->NodePosY;
            NewGraph->AddNode(ResultNode, true);
            ResultNode->CreateNewGuid();
            ResultNode->PostPlacedNewNode();
            ResultNode->AllocateDefaultPins();
        }

        for (const TSharedPtr<FJsonValue>& Value : *OutputsArray)
        {
            const TSharedPtr<FJsonObject>* ParamObj = nullptr;
            if (!Value.IsValid() || !Value->TryGetObject(ParamObj) || !ParamObj)
            {
                return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Each entry of 'outputs' must be an object with 'name' and 'type'"));
            }

            FString ParamName;
            FString ParamType;
            if (!(*ParamObj)->TryGetStringField(TEXT("name"), ParamName) || !(*ParamObj)->TryGetStringField(TEXT("type"), ParamType))
            {
                return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Each entry of 'outputs' needs 'name' and 'type'"));
            }

            FString ContainerType;
            (*ParamObj)->TryGetStringField(TEXT("container_type"), ContainerType);
            FString MapValueType;
            (*ParamObj)->TryGetStringField(TEXT("map_value_type"), MapValueType);

            FEdGraphPinType PinType;
            FString PinTypeError;
            if (!FUnrealMCPCommonUtils::ParsePinType(ParamType, ContainerType, MapValueType, PinType, PinTypeError))
            {
                return FUnrealMCPCommonUtils::CreateErrorResponse(
                    FString::Printf(TEXT("Output '%s': %s"), *ParamName, *PinTypeError));
            }

            if (!ResultNode->CreateUserDefinedPin(FName(*ParamName), PinType, EGPD_Input))
            {
                return FUnrealMCPCommonUtils::CreateErrorResponse(
                    FString::Printf(TEXT("Failed to add output pin: %s"), *ParamName));
            }
            AddedOutputs.Add(ParamName);
        }

        // Wire entry -> result so the new function is valid as soon as it exists.
        UEdGraphPin* EntryThen = EntryNode->FindPin(UEdGraphSchema_K2::PN_Then, EGPD_Output);
        UEdGraphPin* ResultExec = ResultNode->FindPin(UEdGraphSchema_K2::PN_Execute, EGPD_Input);
        if (EntryThen && ResultExec && EntryThen->LinkedTo.Num() == 0)
        {
            EntryThen->MakeLinkTo(ResultExec);
        }
    }

    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("blueprint_name"), BlueprintName);
    ResultObj->SetStringField(TEXT("function_name"), FunctionName);
    ResultObj->SetStringField(TEXT("graph_name"), NewGraph->GetName());

    TArray<TSharedPtr<FJsonValue>> InputsJson;
    for (const FString& Name : AddedInputs)
    {
        InputsJson.Add(MakeShared<FJsonValueString>(Name));
    }
    ResultObj->SetArrayField(TEXT("inputs"), InputsJson);

    TArray<TSharedPtr<FJsonValue>> OutputsJson;
    for (const FString& Name : AddedOutputs)
    {
        OutputsJson.Add(MakeShared<FJsonValueString>(Name));
    }
    ResultObj->SetArrayField(TEXT("outputs"), OutputsJson);

    return ResultObj;
}

// ---------------------------------------------------------------------------
// add_blueprint_struct_node - Make/Break Struct nodes (added 2026-12-06)
// ---------------------------------------------------------------------------

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleAddBlueprintStructNode(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString StructType;
    if (!Params->TryGetStringField(TEXT("struct_type"), StructType))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'struct_type' parameter"));
    }

    FString Operation;
    if (!Params->TryGetStringField(TEXT("operation"), Operation))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'operation' parameter (Make or Break)"));
    }

    const bool bMake = Operation.Equals(TEXT("Make"), ESearchCase::IgnoreCase);
    const bool bBreak = Operation.Equals(TEXT("Break"), ESearchCase::IgnoreCase);
    if (!bMake && !bBreak)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(
            FString::Printf(TEXT("Unknown operation '%s' (expected Make or Break)"), *Operation));
    }

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    FString GraphName;
    Params->TryGetStringField(TEXT("graph_name"), GraphName);
    UEdGraph* Graph = FUnrealMCPCommonUtils::FindGraph(Blueprint, GraphName);
    if (!Graph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Graph not found: %s"), *GraphName));
    }

    // Accept a bare struct name, a full path, or the "Struct:Foo" form used by the
    // pin-type parser, so callers can pass the same string everywhere.
    FString StructLookup = StructType;
    FString Prefix;
    FString Payload;
    if (StructLookup.Split(TEXT(":"), &Prefix, &Payload) && Prefix.Equals(TEXT("Struct"), ESearchCase::IgnoreCase))
    {
        StructLookup = Payload;
    }

    UObject* FoundStruct = FUnrealMCPCommonUtils::FindAssetByNameOrPath(StructLookup, UScriptStruct::StaticClass());
    UScriptStruct* Struct = Cast<UScriptStruct>(FoundStruct);
    if (!Struct)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Struct not found: %s"), *StructType));
    }

    FVector2D NodePosition(0.0f, 0.0f);
    if (Params->HasField(TEXT("node_position")))
    {
        NodePosition = FUnrealMCPCommonUtils::GetVector2DFromJson(Params, TEXT("node_position"));
    }

    UK2Node* NewNode = nullptr;
    if (bMake)
    {
        UK2Node_MakeStruct* MakeNode = NewObject<UK2Node_MakeStruct>(Graph);
        MakeNode->StructType = Struct;
        // Without this the node is treated as a legacy one and shows the
        // "override pin" deprecation state in the editor.
        MakeNode->bMadeAfterOverridePinRemoval = true;
        NewNode = MakeNode;
    }
    else
    {
        UK2Node_BreakStruct* BreakNode = NewObject<UK2Node_BreakStruct>(Graph);
        BreakNode->StructType = Struct;
        BreakNode->bMadeAfterOverridePinRemoval = true;
        NewNode = BreakNode;
    }

    NewNode->NodePosX = NodePosition.X;
    NewNode->NodePosY = NodePosition.Y;
    Graph->AddNode(NewNode, true);
    NewNode->CreateNewGuid();
    NewNode->PostPlacedNewNode();
    NewNode->AllocateDefaultPins();

    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("node_id"), NewNode->NodeGuid.ToString());
    ResultObj->SetStringField(TEXT("operation"), bMake ? TEXT("Make") : TEXT("Break"));
    ResultObj->SetStringField(TEXT("struct_type"), Struct->GetName());

    TArray<TSharedPtr<FJsonValue>> PinsJson;
    for (UEdGraphPin* Pin : NewNode->Pins)
    {
        if (Pin)
        {
            PinsJson.Add(MakeShared<FJsonValueString>(Pin->PinName.ToString()));
        }
    }
    ResultObj->SetArrayField(TEXT("pins"), PinsJson);
    return ResultObj;
}

// ---------------------------------------------------------------------------
// add_blueprint_cast_node - Cast To <Class> (added 2026-12-07)
// ---------------------------------------------------------------------------

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleAddBlueprintCastNode(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString TargetClassName;
    if (!Params->TryGetStringField(TEXT("target_class"), TargetClassName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'target_class' parameter"));
    }

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    FString GraphName;
    Params->TryGetStringField(TEXT("graph_name"), GraphName);
    UEdGraph* Graph = FUnrealMCPCommonUtils::FindGraph(Blueprint, GraphName);
    if (!Graph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Graph not found: %s"), *GraphName));
    }

    // Resolve the class: a /Script path, a Blueprint asset name (use its generated
    // class), or an already-generated class name ending in _C.
    UClass* TargetClass = LoadClass<UObject>(nullptr, *TargetClassName);
    if (!TargetClass)
    {
        UObject* FoundAsset = FUnrealMCPCommonUtils::FindAssetByNameOrPath(TargetClassName, nullptr);
        if (UBlueprint* AsBlueprint = Cast<UBlueprint>(FoundAsset))
        {
            TargetClass = AsBlueprint->GeneratedClass;
        }
        else if (UClass* AsClass = Cast<UClass>(FoundAsset))
        {
            TargetClass = AsClass;
        }
    }
    if (!TargetClass && !TargetClassName.EndsWith(TEXT("_C")))
    {
        UObject* FoundGenerated = FUnrealMCPCommonUtils::FindAssetByNameOrPath(TargetClassName + TEXT("_C"), nullptr);
        TargetClass = Cast<UClass>(FoundGenerated);
    }
    if (!TargetClass)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(
            FString::Printf(TEXT("Class not found for cast: %s"), *TargetClassName));
    }

    FVector2D NodePosition(0.0f, 0.0f);
    if (Params->HasField(TEXT("node_position")))
    {
        NodePosition = FUnrealMCPCommonUtils::GetVector2DFromJson(Params, TEXT("node_position"));
    }

    bool bIsPure = false;
    if (Params->HasField(TEXT("is_pure")))
    {
        bIsPure = Params->GetBoolField(TEXT("is_pure"));
    }

    UK2Node_DynamicCast* CastNode = NewObject<UK2Node_DynamicCast>(Graph);
    CastNode->TargetType = TargetClass;
    CastNode->SetPurity(bIsPure);
    CastNode->NodePosX = NodePosition.X;
    CastNode->NodePosY = NodePosition.Y;
    Graph->AddNode(CastNode, true);
    CastNode->CreateNewGuid();
    CastNode->PostPlacedNewNode();
    CastNode->AllocateDefaultPins();

    FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("node_id"), CastNode->NodeGuid.ToString());
    ResultObj->SetStringField(TEXT("target_class"), TargetClass->GetName());
    ResultObj->SetBoolField(TEXT("is_pure"), bIsPure);

    TArray<TSharedPtr<FJsonValue>> PinsJson;
    for (UEdGraphPin* Pin : CastNode->Pins)
    {
        if (Pin)
        {
            PinsJson.Add(MakeShared<FJsonValueString>(Pin->PinName.ToString()));
        }
    }
    ResultObj->SetArrayField(TEXT("pins"), PinsJson);
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleAddBlueprintCustomEventNode(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString EventName;
    if (!Params->TryGetStringField(TEXT("event_name"), EventName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'event_name' parameter"));
    }

    FString GraphName;
    Params->TryGetStringField(TEXT("graph_name"), GraphName);

    FVector2D NodePosition(0.0f, 0.0f);
    if (Params->HasField(TEXT("node_position")))
    {
        NodePosition = FUnrealMCPCommonUtils::GetVector2DFromJson(Params, TEXT("node_position"));
    }

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    UEdGraph* TargetGraph = FUnrealMCPCommonUtils::FindGraph(Blueprint, GraphName);
    if (!TargetGraph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Graph not found: %s"), *GraphName));
    }

    // Reuse an existing custom event with the same name instead of creating a duplicate.
    for (UEdGraphNode* Node : TargetGraph->Nodes)
    {
        UK2Node_CustomEvent* Existing = Cast<UK2Node_CustomEvent>(Node);
        if (Existing && Existing->CustomFunctionName == FName(*EventName))
        {
            TSharedPtr<FJsonObject> ExistingObj = MakeShared<FJsonObject>();
            ExistingObj->SetStringField(TEXT("node_id"), Existing->NodeGuid.ToString());
            ExistingObj->SetStringField(TEXT("event_name"), EventName);
            ExistingObj->SetBoolField(TEXT("already_existed"), true);
            return ExistingObj;
        }
    }

    UK2Node_CustomEvent* EventNode = NewObject<UK2Node_CustomEvent>(TargetGraph);
    if (!EventNode)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create custom event node"));
    }
    EventNode->CustomFunctionName = FName(*EventName);
    EventNode->SetFlags(RF_Transactional);
    EventNode->NodePosX = NodePosition.X;
    EventNode->NodePosY = NodePosition.Y;
    TargetGraph->AddNode(EventNode, true, false);
    EventNode->CreateNewGuid();
    EventNode->PostPlacedNewNode();
    EventNode->AllocateDefaultPins();

    // Optional input parameters. On an event node these show up as OUTPUT pins.
    TArray<FString> AddedPins;
    const TArray<TSharedPtr<FJsonValue>>* InputsArray = nullptr;
    if (Params->TryGetArrayField(TEXT("inputs"), InputsArray) && InputsArray)
    {
        for (const TSharedPtr<FJsonValue>& Value : *InputsArray)
        {
            const TSharedPtr<FJsonObject>* PinObj = nullptr;
            if (!Value->TryGetObject(PinObj) || !PinObj)
            {
                continue;
            }

            FString PinName, PinTypeString, ContainerType, MapValueType;
            (*PinObj)->TryGetStringField(TEXT("name"), PinName);
            (*PinObj)->TryGetStringField(TEXT("type"), PinTypeString);
            (*PinObj)->TryGetStringField(TEXT("container_type"), ContainerType);
            (*PinObj)->TryGetStringField(TEXT("map_value_type"), MapValueType);

            if (PinName.IsEmpty() || PinTypeString.IsEmpty())
            {
                return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Each entry of 'inputs' needs both 'name' and 'type'"));
            }

            FEdGraphPinType ResolvedType;
            FString ParseError;
            if (!FUnrealMCPCommonUtils::ParsePinType(PinTypeString, ContainerType, MapValueType, ResolvedType, ParseError))
            {
                return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Input '%s': %s"), *PinName, *ParseError));
            }

            if (EventNode->CreateUserDefinedPin(FName(*PinName), ResolvedType, EGPD_Output))
            {
                AddedPins.Add(PinName);
            }
        }
        EventNode->ReconstructNode();
    }

    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("node_id"), EventNode->NodeGuid.ToString());
    ResultObj->SetStringField(TEXT("event_name"), EventName);
    ResultObj->SetBoolField(TEXT("already_existed"), false);
    TArray<TSharedPtr<FJsonValue>> PinArray;
    for (const FString& PinName : AddedPins)
    {
        PinArray.Add(MakeShared<FJsonValueString>(PinName));
    }
    ResultObj->SetArrayField(TEXT("input_pins"), PinArray);
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleAddBlueprintEventDispatcherBinding(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString DispatcherName;
    if (!Params->TryGetStringField(TEXT("dispatcher_name"), DispatcherName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'dispatcher_name' parameter"));
    }

    FString OwnerBlueprintName, ComponentName, EventName, GraphName;
    Params->TryGetStringField(TEXT("owner_blueprint"), OwnerBlueprintName);
    Params->TryGetStringField(TEXT("component_name"), ComponentName);
    Params->TryGetStringField(TEXT("event_name"), EventName);
    Params->TryGetStringField(TEXT("graph_name"), GraphName);

    FVector2D NodePosition(0.0f, 0.0f);
    if (Params->HasField(TEXT("node_position")))
    {
        NodePosition = FUnrealMCPCommonUtils::GetVector2DFromJson(Params, TEXT("node_position"));
    }

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    UEdGraph* TargetGraph = FUnrealMCPCommonUtils::FindGraph(Blueprint, GraphName);
    if (!TargetGraph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Graph not found: %s"), *GraphName));
    }

    UClass* SelfClass = Blueprint->SkeletonGeneratedClass ? Blueprint->SkeletonGeneratedClass : Blueprint->GeneratedClass;

    // Work out which class declares the dispatcher.
    UClass* OwnerClass = nullptr;
    if (!OwnerBlueprintName.IsEmpty())
    {
        UBlueprint* OwnerBlueprint = FUnrealMCPCommonUtils::FindBlueprint(OwnerBlueprintName);
        if (!OwnerBlueprint || !OwnerBlueprint->GeneratedClass)
        {
            return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Owner blueprint not found: %s"), *OwnerBlueprintName));
        }
        OwnerClass = OwnerBlueprint->GeneratedClass;
    }
    else if (!ComponentName.IsEmpty())
    {
        FObjectProperty* ComponentProperty = FindFProperty<FObjectProperty>(SelfClass, *ComponentName);
        if (!ComponentProperty || !ComponentProperty->PropertyClass)
        {
            return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Component not found on %s: %s"), *BlueprintName, *ComponentName));
        }
        OwnerClass = ComponentProperty->PropertyClass;
    }
    else
    {
        OwnerClass = SelfClass;
    }

    if (!OwnerClass)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Could not resolve the class that declares the dispatcher"));
    }

    FMulticastDelegateProperty* DelegateProperty = FindFProperty<FMulticastDelegateProperty>(OwnerClass, *DispatcherName);
    if (!DelegateProperty)
    {
        TArray<FString> Available;
        for (TFieldIterator<FMulticastDelegateProperty> It(OwnerClass); It; ++It)
        {
            Available.Add(It->GetName());
        }
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(
            TEXT("Event dispatcher '%s' not found on %s. Available dispatchers: %s"),
            *DispatcherName, *OwnerClass->GetName(),
            Available.Num() > 0 ? *FString::Join(Available, TEXT(", ")) : TEXT("(none)")));
    }

    UFunction* SignatureFunction = DelegateProperty->SignatureFunction;
    if (!SignatureFunction)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Dispatcher '%s' has no signature function"), *DispatcherName));
    }

    if (EventName.IsEmpty())
    {
        EventName = FString::Printf(TEXT("Handle%s"), *DispatcherName);
    }

    // Reuse an existing custom event of that name, so calling this twice is harmless.
    UK2Node_CustomEvent* EventNode = nullptr;
    for (UEdGraphNode* Node : TargetGraph->Nodes)
    {
        UK2Node_CustomEvent* Existing = Cast<UK2Node_CustomEvent>(Node);
        if (Existing && Existing->CustomFunctionName == FName(*EventName))
        {
            EventNode = Existing;
            break;
        }
    }

    const bool bReusedEvent = (EventNode != nullptr);
    if (!EventNode)
    {
        EventNode = UK2Node_CustomEvent::CreateFromFunction(
            FVector2D(NodePosition.X, NodePosition.Y + 200.0f),
            TargetGraph, EventName, SignatureFunction, false);
    }
    if (!EventNode)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create the bound custom event node"));
    }

    const bool bSelfContext = (OwnerClass == Blueprint->GeneratedClass || OwnerClass == Blueprint->SkeletonGeneratedClass);

    UK2Node_AddDelegate* AddDelegateNode = NewObject<UK2Node_AddDelegate>(TargetGraph);
    if (!AddDelegateNode)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create the Add Delegate node"));
    }
    AddDelegateNode->SetFlags(RF_Transactional);
    AddDelegateNode->SetFromProperty(DelegateProperty, bSelfContext, OwnerClass);
    AddDelegateNode->NodePosX = NodePosition.X;
    AddDelegateNode->NodePosY = NodePosition.Y;
    TargetGraph->AddNode(AddDelegateNode, true, false);
    AddDelegateNode->CreateNewGuid();
    AddDelegateNode->PostPlacedNewNode();
    AddDelegateNode->AllocateDefaultPins();

    // Wire the event's delegate output into the Add Delegate node.
    bool bDelegateLinked = false;
    UEdGraphPin* DelegatePin = AddDelegateNode->GetDelegatePin();
    UEdGraphPin* EventDelegateOutput = EventNode->FindPin(UK2Node_Event::DelegateOutputName, EGPD_Output);
    if (DelegatePin && EventDelegateOutput)
    {
        DelegatePin->MakeLinkTo(EventDelegateOutput);
        bDelegateLinked = true;
    }

    // When the dispatcher lives on a component, wire a reference to it into the self pin.
    FString ComponentNodeId;
    bool bSelfLinked = false;
    if (!bSelfContext && !ComponentName.IsEmpty())
    {
        UK2Node_VariableGet* ComponentNode = FUnrealMCPCommonUtils::CreateVariableGetNode(
            TargetGraph, Blueprint, ComponentName,
            FVector2D(NodePosition.X - 320.0f, NodePosition.Y + 90.0f), nullptr);
        if (ComponentNode)
        {
            ComponentNodeId = ComponentNode->NodeGuid.ToString();
            UEdGraphPin* SelfPin = AddDelegateNode->FindPin(UEdGraphSchema_K2::PN_Self, EGPD_Input);
            UEdGraphPin* ComponentOutput = ComponentNode->FindPin(FName(*ComponentName), EGPD_Output);
            if (SelfPin && ComponentOutput)
            {
                SelfPin->MakeLinkTo(ComponentOutput);
                bSelfLinked = true;
            }
        }
    }

    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("event_node_id"), EventNode->NodeGuid.ToString());
    ResultObj->SetStringField(TEXT("add_delegate_node_id"), AddDelegateNode->NodeGuid.ToString());
    ResultObj->SetStringField(TEXT("event_name"), EventName);
    ResultObj->SetStringField(TEXT("dispatcher_owner"), OwnerClass->GetName());
    ResultObj->SetBoolField(TEXT("reused_existing_event"), bReusedEvent);
    ResultObj->SetBoolField(TEXT("delegate_pin_linked"), bDelegateLinked);
    ResultObj->SetBoolField(TEXT("self_pin_linked"), bSelfLinked);
    if (!ComponentNodeId.IsEmpty())
    {
        ResultObj->SetStringField(TEXT("component_node_id"), ComponentNodeId);
    }

    TArray<TSharedPtr<FJsonValue>> EventPins;
    for (UEdGraphPin* Pin : EventNode->Pins)
    {
        if (Pin && Pin->Direction == EGPD_Output && Pin->PinName != UK2Node_Event::DelegateOutputName)
        {
            EventPins.Add(MakeShared<FJsonValueString>(Pin->PinName.ToString()));
        }
    }
    ResultObj->SetArrayField(TEXT("event_output_pins"), EventPins);
    ResultObj->SetStringField(TEXT("note"),
        TEXT("The Add Delegate node still needs its 'execute' pin driven (usually from BeginPlay). Use connect_blueprint_nodes."));
    return ResultObj;
}

namespace
{
    // The Enhanced Input node type lives in the EnhancedInput plugin, not in the engine.
    // Linking against it would make this whole plugin fail to build or load wherever
    // EnhancedInput is switched off, so everything below goes through reflection and
    // this command simply reports itself unavailable instead.
    static const TCHAR* EnhancedInputNodeClassPath = TEXT("/Script/InputBlueprintNodes.K2Node_EnhancedInputAction");
    static const TCHAR* InputActionClassPath = TEXT("/Script/EnhancedInput.InputAction");

    static UClass* FindEnhancedInputNodeClass()
    {
        return FindObject<UClass>(nullptr, EnhancedInputNodeClassPath);
    }

    static UClass* FindInputActionClass()
    {
        return FindObject<UClass>(nullptr, InputActionClassPath);
    }

    /** Resolve an Input Action asset from a content path or a bare asset name. */
    static UObject* ResolveInputActionAsset(const FString& ActionName, UClass* InputActionClass, TArray<FString>& OutAvailable)
    {
        if (ActionName.Contains(TEXT("/")))
        {
            // Accept both "/Game/Dir/IA_Foo" and the full "/Game/Dir/IA_Foo.IA_Foo".
            TArray<FString> Candidates;
            Candidates.Add(ActionName);
            int32 SlashIndex = INDEX_NONE;
            if (!ActionName.Contains(TEXT(".")) && ActionName.FindLastChar(TEXT('/'), SlashIndex))
            {
                Candidates.Add(ActionName + TEXT(".") + ActionName.Mid(SlashIndex + 1));
            }

            for (const FString& Candidate : Candidates)
            {
                if (UObject* Loaded = LoadObject<UObject>(nullptr, *Candidate))
                {
                    if (Loaded->IsA(InputActionClass))
                    {
                        return Loaded;
                    }
                }
            }
        }

        FAssetRegistryModule& AssetRegistryModule =
            FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));

        TArray<FAssetData> Assets;
        AssetRegistryModule.Get().GetAssetsByClass(InputActionClass->GetClassPathName(), Assets);

        const FString BareName = FPaths::GetBaseFilename(ActionName);
        UObject* Match = nullptr;
        for (const FAssetData& Asset : Assets)
        {
            OutAvailable.Add(Asset.AssetName.ToString());
            if (!Match && Asset.AssetName.ToString().Equals(BareName, ESearchCase::IgnoreCase))
            {
                Match = Asset.GetAsset();
            }
        }
        return Match;
    }
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintNodeCommands::HandleAddBlueprintEnhancedInputActionNode(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString ActionName;
    if (!Params->TryGetStringField(TEXT("action_name"), ActionName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'action_name' parameter"));
    }

    UClass* NodeClass = FindEnhancedInputNodeClass();
    UClass* InputActionClass = FindInputActionClass();
    if (!NodeClass || !InputActionClass)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT(
            "The EnhancedInput plugin is not loaded in this project, so Enhanced Input nodes "
            "cannot be created. Enable it in Edit > Plugins, or use add_blueprint_input_action_node "
            "if the project is on the legacy input system."));
    }

    FObjectPropertyBase* ActionProperty = FindFProperty<FObjectPropertyBase>(NodeClass, TEXT("InputAction"));
    if (!ActionProperty)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT(
            "K2Node_EnhancedInputAction has no 'InputAction' property in this engine version."));
    }

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(
            FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    FString GraphName;
    UEdGraph* Graph = nullptr;
    if (Params->TryGetStringField(TEXT("graph_name"), GraphName) && !GraphName.IsEmpty())
    {
        Graph = FUnrealMCPCommonUtils::FindGraph(Blueprint, GraphName);
        if (!Graph)
        {
            return FUnrealMCPCommonUtils::CreateErrorResponse(
                FString::Printf(TEXT("Graph not found: %s"), *GraphName));
        }
    }
    else
    {
        Graph = FUnrealMCPCommonUtils::FindOrCreateEventGraph(Blueprint);
    }

    if (!Graph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to get event graph"));
    }

    TArray<FString> Available;
    UObject* InputAction = ResolveInputActionAsset(ActionName, InputActionClass, Available);
    if (!InputAction)
    {
        Available.Sort();
        const int32 ShowCount = FMath::Min(Available.Num(), 40);
        FString Listed;
        for (int32 Index = 0; Index < ShowCount; ++Index)
        {
            Listed += (Index > 0 ? TEXT(", ") : TEXT("")) + Available[Index];
        }
        if (Available.Num() > ShowCount)
        {
            Listed += FString::Printf(TEXT(", ... (%d more)"), Available.Num() - ShowCount);
        }
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(
            TEXT("Input Action not found: %s. Available Input Actions: %s"), *ActionName, *Listed));
    }

    auto BuildPinArray = [](UEdGraphNode* Node)
    {
        TArray<TSharedPtr<FJsonValue>> PinNames;
        for (UEdGraphPin* Pin : Node->Pins)
        {
            PinNames.Add(MakeShared<FJsonValueString>(Pin->PinName.ToString()));
        }
        return PinNames;
    };

    // A second event node for the same action would fail to compile, so hand back
    // the one already in the graph.
    for (UEdGraphNode* Node : Graph->Nodes)
    {
        if (Node && Node->IsA(NodeClass) &&
            ActionProperty->GetObjectPropertyValue_InContainer(Node) == InputAction)
        {
            TSharedPtr<FJsonObject> ExistingObj = MakeShared<FJsonObject>();
            ExistingObj->SetStringField(TEXT("node_id"), Node->NodeGuid.ToString());
            ExistingObj->SetStringField(TEXT("action_name"), InputAction->GetName());
            ExistingObj->SetBoolField(TEXT("already_existed"), true);
            ExistingObj->SetArrayField(TEXT("pins"), BuildPinArray(Node));
            return ExistingObj;
        }
    }

    FVector2D NodePosition(0.0f, 0.0f);
    if (Params->HasField(TEXT("node_position")))
    {
        NodePosition = FUnrealMCPCommonUtils::GetVector2DFromJson(Params, TEXT("node_position"));
    }

    UEdGraphNode* NewNode = NewObject<UEdGraphNode>(Graph, NodeClass);
    if (!NewNode)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create Enhanced Input node"));
    }

    ActionProperty->SetObjectPropertyValue_InContainer(NewNode, InputAction);
    NewNode->NodePosX = NodePosition.X;
    NewNode->NodePosY = NodePosition.Y;

    Graph->AddNode(NewNode, false, false);
    NewNode->CreateNewGuid();
    NewNode->PostPlacedNewNode();
    NewNode->AllocateDefaultPins();

    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("node_id"), NewNode->NodeGuid.ToString());
    ResultObj->SetStringField(TEXT("action_name"), InputAction->GetName());
    ResultObj->SetStringField(TEXT("action_path"), InputAction->GetPathName());
    ResultObj->SetBoolField(TEXT("already_existed"), false);
    ResultObj->SetArrayField(TEXT("pins"), BuildPinArray(NewNode));
    ResultObj->SetStringField(TEXT("note"),
        TEXT("Drive 'Triggered' into your handler's exec pin, and wire the 'InputAction' output "
             "pin if the handler takes the action as an argument."));
    return ResultObj;
}
