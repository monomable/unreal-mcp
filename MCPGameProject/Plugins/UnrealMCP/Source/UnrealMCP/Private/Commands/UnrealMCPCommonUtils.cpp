#include "Commands/UnrealMCPCommonUtils.h"
#include "GameFramework/Actor.h"
#include "Engine/Blueprint.h"
#include "Engine/EngineTypes.h"
#include "UObject/UnrealType.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "K2Node.h"
#include "K2Node_Event.h"
#include "K2Node_CallFunction.h"
#include "K2Node_CallArrayFunction.h"
#include "K2Node_VariableGet.h"
#include "K2Node_VariableSet.h"
#include "K2Node_InputAction.h"
#include "K2Node_Self.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_ExecutionSequence.h"
#include "K2Node_Composite.h"
#include "EdGraphSchema_K2.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "UObject/UObjectIterator.h"
#include "Engine/Selection.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "EditorAssetLibrary.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "BlueprintNodeSpawner.h"
#include "BlueprintActionDatabase.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "JsonObjectConverter.h"

// JSON Utilities
TSharedPtr<FJsonObject> FUnrealMCPCommonUtils::CreateErrorResponse(const FString& Message)
{
    TSharedPtr<FJsonObject> ResponseObject = MakeShared<FJsonObject>();
    ResponseObject->SetBoolField(TEXT("success"), false);
    ResponseObject->SetStringField(TEXT("error"), Message);
    return ResponseObject;
}

TSharedPtr<FJsonObject> FUnrealMCPCommonUtils::CreateSuccessResponse(const TSharedPtr<FJsonObject>& Data)
{
    TSharedPtr<FJsonObject> ResponseObject = MakeShared<FJsonObject>();
    ResponseObject->SetBoolField(TEXT("success"), true);
    
    if (Data.IsValid())
    {
        ResponseObject->SetObjectField(TEXT("data"), Data);
    }
    
    return ResponseObject;
}

void FUnrealMCPCommonUtils::GetIntArrayFromJson(const TSharedPtr<FJsonObject>& JsonObject, const FString& FieldName, TArray<int32>& OutArray)
{
    OutArray.Reset();
    
    if (!JsonObject->HasField(FieldName))
    {
        return;
    }
    
    const TArray<TSharedPtr<FJsonValue>>* JsonArray;
    if (JsonObject->TryGetArrayField(FieldName, JsonArray))
    {
        for (const TSharedPtr<FJsonValue>& Value : *JsonArray)
        {
            OutArray.Add((int32)Value->AsNumber());
        }
    }
}

void FUnrealMCPCommonUtils::GetFloatArrayFromJson(const TSharedPtr<FJsonObject>& JsonObject, const FString& FieldName, TArray<float>& OutArray)
{
    OutArray.Reset();
    
    if (!JsonObject->HasField(FieldName))
    {
        return;
    }
    
    const TArray<TSharedPtr<FJsonValue>>* JsonArray;
    if (JsonObject->TryGetArrayField(FieldName, JsonArray))
    {
        for (const TSharedPtr<FJsonValue>& Value : *JsonArray)
        {
            OutArray.Add((float)Value->AsNumber());
        }
    }
}

FVector2D FUnrealMCPCommonUtils::GetVector2DFromJson(const TSharedPtr<FJsonObject>& JsonObject, const FString& FieldName)
{
    FVector2D Result(0.0f, 0.0f);
    
    if (!JsonObject->HasField(FieldName))
    {
        return Result;
    }
    
    const TArray<TSharedPtr<FJsonValue>>* JsonArray;
    if (JsonObject->TryGetArrayField(FieldName, JsonArray) && JsonArray->Num() >= 2)
    {
        Result.X = (float)(*JsonArray)[0]->AsNumber();
        Result.Y = (float)(*JsonArray)[1]->AsNumber();
    }
    
    return Result;
}

FVector FUnrealMCPCommonUtils::GetVectorFromJson(const TSharedPtr<FJsonObject>& JsonObject, const FString& FieldName)
{
    FVector Result(0.0f, 0.0f, 0.0f);
    
    if (!JsonObject->HasField(FieldName))
    {
        return Result;
    }
    
    const TArray<TSharedPtr<FJsonValue>>* JsonArray;
    if (JsonObject->TryGetArrayField(FieldName, JsonArray) && JsonArray->Num() >= 3)
    {
        Result.X = (float)(*JsonArray)[0]->AsNumber();
        Result.Y = (float)(*JsonArray)[1]->AsNumber();
        Result.Z = (float)(*JsonArray)[2]->AsNumber();
    }
    
    return Result;
}

FRotator FUnrealMCPCommonUtils::GetRotatorFromJson(const TSharedPtr<FJsonObject>& JsonObject, const FString& FieldName)
{
    FRotator Result(0.0f, 0.0f, 0.0f);
    
    if (!JsonObject->HasField(FieldName))
    {
        return Result;
    }
    
    const TArray<TSharedPtr<FJsonValue>>* JsonArray;
    if (JsonObject->TryGetArrayField(FieldName, JsonArray) && JsonArray->Num() >= 3)
    {
        Result.Pitch = (float)(*JsonArray)[0]->AsNumber();
        Result.Yaw = (float)(*JsonArray)[1]->AsNumber();
        Result.Roll = (float)(*JsonArray)[2]->AsNumber();
    }
    
    return Result;
}

// Blueprint Utilities
UBlueprint* FUnrealMCPCommonUtils::FindBlueprint(const FString& BlueprintName)
{
    return FindBlueprintByName(BlueprintName);
}

UBlueprint* FUnrealMCPCommonUtils::FindBlueprintByName(const FString& BlueprintName)
{
    // If a full/partial content path was passed in (e.g. "/Game/Dev/Assets/.../AC_Flight"),
    // use it as-is instead of blindly prefixing "/Game/Blueprints/", which previously produced
    // malformed double-slash package names (fatal error) for any already-rooted path.
    if (BlueprintName.StartsWith(TEXT("/Game/")))
    {
        if (UBlueprint* Blueprint = LoadObject<UBlueprint>(nullptr, *BlueprintName))
        {
            return Blueprint;
        }
    }
    else
    {
        FString AssetPath = TEXT("/Game/Blueprints/") + BlueprintName;
        if (UBlueprint* Blueprint = LoadObject<UBlueprint>(nullptr, *AssetPath))
        {
            return Blueprint;
        }
    }

    // Fallback: search the asset registry for a Blueprint asset with this exact name anywhere
    // in the project, so callers don't need to know the exact folder.
    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
    TArray<FAssetData> AssetData;
    // bSearchSubClasses=true - otherwise this only matches plain UBlueprint assets and misses
    // every subclass (UWidgetBlueprint, UAnimBlueprint, etc.), which is most of the project.
    AssetRegistryModule.Get().GetAssetsByClass(UBlueprint::StaticClass()->GetClassPathName(), AssetData, true);

    const FString TargetName = FPaths::GetBaseFilename(BlueprintName);
    for (const FAssetData& Asset : AssetData)
    {
        if (Asset.AssetName.ToString().Equals(TargetName, ESearchCase::IgnoreCase))
        {
            return Cast<UBlueprint>(Asset.GetAsset());
        }
    }

    return nullptr;
}

UEdGraph* FUnrealMCPCommonUtils::FindOrCreateEventGraph(UBlueprint* Blueprint)
{
    if (!Blueprint)
    {
        return nullptr;
    }
    
    // Try to find the event graph
    for (UEdGraph* Graph : Blueprint->UbergraphPages)
    {
        if (Graph->GetName().Contains(TEXT("EventGraph")))
        {
            return Graph;
        }
    }
    
    // Create a new event graph if none exists
    UEdGraph* NewGraph = FBlueprintEditorUtils::CreateNewGraph(Blueprint, FName(TEXT("EventGraph")), UEdGraph::StaticClass(), UEdGraphSchema_K2::StaticClass());
    FBlueprintEditorUtils::AddUbergraphPage(Blueprint, NewGraph);
    return NewGraph;
}

void FUnrealMCPCommonUtils::GatherNestedGraphs(UEdGraph* Graph, TArray<UEdGraph*>& OutNestedGraphs)
{
    if (!Graph)
    {
        return;
    }

    for (UEdGraphNode* Node : Graph->Nodes)
    {
        UK2Node_Composite* CompositeNode = Cast<UK2Node_Composite>(Node);
        if (CompositeNode && CompositeNode->BoundGraph && !OutNestedGraphs.Contains(CompositeNode->BoundGraph))
        {
            OutNestedGraphs.Add(CompositeNode->BoundGraph);
            // Composites can be collapsed inside other composites - recurse to find those too.
            GatherNestedGraphs(CompositeNode->BoundGraph, OutNestedGraphs);
        }
    }
}

UEdGraph* FUnrealMCPCommonUtils::FindGraph(UBlueprint* Blueprint, const FString& GraphName)
{
    if (!Blueprint)
    {
        return nullptr;
    }

    if (GraphName.IsEmpty() || GraphName.Equals(TEXT("EventGraph"), ESearchCase::IgnoreCase))
    {
        return FindOrCreateEventGraph(Blueprint);
    }

    for (UEdGraph* Graph : Blueprint->FunctionGraphs)
    {
        if (Graph->GetName().Equals(GraphName, ESearchCase::IgnoreCase))
        {
            return Graph;
        }
    }

    for (UEdGraph* Graph : Blueprint->UbergraphPages)
    {
        if (Graph->GetName().Equals(GraphName, ESearchCase::IgnoreCase))
        {
            return Graph;
        }
    }

    // Not found at the top level - GraphName may refer to a collapsed/composite ("folded")
    // sub-graph nested inside an event graph or function graph. Walk every top-level graph's
    // composite nodes recursively (composites can contain further composites) and match by name.
    TArray<UEdGraph*> NestedGraphs;
    for (UEdGraph* Graph : Blueprint->UbergraphPages)
    {
        GatherNestedGraphs(Graph, NestedGraphs);
    }
    for (UEdGraph* Graph : Blueprint->FunctionGraphs)
    {
        GatherNestedGraphs(Graph, NestedGraphs);
    }

    for (UEdGraph* Nested : NestedGraphs)
    {
        if (Nested && Nested->GetName().Equals(GraphName, ESearchCase::IgnoreCase))
        {
            return Nested;
        }
    }

    return nullptr;
}

// Blueprint node utilities
UK2Node_Event* FUnrealMCPCommonUtils::CreateEventNode(UEdGraph* Graph, const FString& EventName, const FVector2D& Position)
{
    if (!Graph)
    {
        return nullptr;
    }
    
    UBlueprint* Blueprint = FBlueprintEditorUtils::FindBlueprintForGraph(Graph);
    if (!Blueprint)
    {
        return nullptr;
    }
    
    // Check for existing event node with this exact name
    for (UEdGraphNode* Node : Graph->Nodes)
    {
        UK2Node_Event* EventNode = Cast<UK2Node_Event>(Node);
        if (EventNode && EventNode->EventReference.GetMemberName() == FName(*EventName))
        {
            UE_LOG(LogTemp, Display, TEXT("Using existing event node with name %s (ID: %s)"), 
                *EventName, *EventNode->NodeGuid.ToString());
            return EventNode;
        }
    }

    // No existing node found, create a new one
    UK2Node_Event* EventNode = nullptr;
    
    // Find the function to create the event
    UClass* BlueprintClass = Blueprint->GeneratedClass;
    UFunction* EventFunction = BlueprintClass->FindFunctionByName(FName(*EventName));
    
    if (EventFunction)
    {
        EventNode = NewObject<UK2Node_Event>(Graph);
        EventNode->EventReference.SetExternalMember(FName(*EventName), BlueprintClass);
        EventNode->NodePosX = Position.X;
        EventNode->NodePosY = Position.Y;
        Graph->AddNode(EventNode, true);
        EventNode->PostPlacedNewNode();
        EventNode->AllocateDefaultPins();
        UE_LOG(LogTemp, Display, TEXT("Created new event node with name %s (ID: %s)"), 
            *EventName, *EventNode->NodeGuid.ToString());
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to find function for event name: %s"), *EventName);
    }
    
    return EventNode;
}

UK2Node_CallFunction* FUnrealMCPCommonUtils::CreateFunctionCallNode(UEdGraph* Graph, UFunction* Function, const FVector2D& Position)
{
    if (!Graph || !Function)
    {
        return nullptr;
    }
    
    // Functions tagged with "ArrayParm" metadata (UKismetArrayLibrary::Array_Add/Remove/Contains/
    // etc.) only get their wildcard Array/Item pins resolved via UK2Node_CallArrayFunction's
    // NotifyPinConnectionListChanged override. A plain UK2Node_CallFunction has no such override,
    // so those pins stay stuck as unresolved wildcards forever - even after linking - and the
    // Blueprint fails to compile with "type could not be determined" errors. Map/Set library
    // functions (Map_Add, Map_Find, etc.) don't need this: their wildcard resolution is generic,
    // built directly into the base UK2Node_CallFunction.
    UK2Node_CallFunction* FunctionNode = Function->HasMetaData(TEXT("ArrayParm"))
        ? static_cast<UK2Node_CallFunction*>(NewObject<UK2Node_CallArrayFunction>(Graph))
        : NewObject<UK2Node_CallFunction>(Graph);
    FunctionNode->SetFromFunction(Function);
    FunctionNode->NodePosX = Position.X;
    FunctionNode->NodePosY = Position.Y;
    Graph->AddNode(FunctionNode, true);
    FunctionNode->CreateNewGuid();
    FunctionNode->PostPlacedNewNode();
    FunctionNode->AllocateDefaultPins();
    
    return FunctionNode;
}

UK2Node_VariableGet* FUnrealMCPCommonUtils::CreateVariableGetNode(UEdGraph* Graph, UBlueprint* Blueprint, const FString& VariableName, const FVector2D& Position, UClass* OwnerClass)
{
    if (!Graph || !Blueprint)
    {
        return nullptr;
    }

    UK2Node_VariableGet* VariableGetNode = NewObject<UK2Node_VariableGet>(Graph);

    FName VarName(*VariableName);
    UClass* SearchClass = OwnerClass ? OwnerClass : Blueprint->GeneratedClass.Get();
    FProperty* Property = FindFProperty<FProperty>(SearchClass, VarName);

    if (Property)
    {
        const bool bSelfContext = (SearchClass == Blueprint->GeneratedClass);
        VariableGetNode->VariableReference.SetFromField<FProperty>(Property, bSelfContext);
        VariableGetNode->NodePosX = Position.X;
        VariableGetNode->NodePosY = Position.Y;
        Graph->AddNode(VariableGetNode, true);
        VariableGetNode->CreateNewGuid();
        VariableGetNode->PostPlacedNewNode();
        VariableGetNode->AllocateDefaultPins();

        return VariableGetNode;
    }

    return nullptr;
}

UK2Node_VariableSet* FUnrealMCPCommonUtils::CreateVariableSetNode(UEdGraph* Graph, UBlueprint* Blueprint, const FString& VariableName, const FVector2D& Position, UClass* OwnerClass)
{
    if (!Graph || !Blueprint)
    {
        return nullptr;
    }

    UK2Node_VariableSet* VariableSetNode = NewObject<UK2Node_VariableSet>(Graph);

    FName VarName(*VariableName);
    UClass* SearchClass = OwnerClass ? OwnerClass : Blueprint->GeneratedClass.Get();
    FProperty* Property = FindFProperty<FProperty>(SearchClass, VarName);

    if (Property)
    {
        const bool bSelfContext = (SearchClass == Blueprint->GeneratedClass);
        VariableSetNode->VariableReference.SetFromField<FProperty>(Property, bSelfContext);
        VariableSetNode->NodePosX = Position.X;
        VariableSetNode->NodePosY = Position.Y;
        Graph->AddNode(VariableSetNode, true);
        VariableSetNode->CreateNewGuid();
        VariableSetNode->PostPlacedNewNode();
        VariableSetNode->AllocateDefaultPins();

        return VariableSetNode;
    }

    return nullptr;
}

UK2Node_InputAction* FUnrealMCPCommonUtils::CreateInputActionNode(UEdGraph* Graph, const FString& ActionName, const FVector2D& Position)
{
    if (!Graph)
    {
        return nullptr;
    }
    
    UK2Node_InputAction* InputActionNode = NewObject<UK2Node_InputAction>(Graph);
    InputActionNode->InputActionName = FName(*ActionName);
    InputActionNode->NodePosX = Position.X;
    InputActionNode->NodePosY = Position.Y;
    Graph->AddNode(InputActionNode, true);
    InputActionNode->CreateNewGuid();
    InputActionNode->PostPlacedNewNode();
    InputActionNode->AllocateDefaultPins();
    
    return InputActionNode;
}

UK2Node_Self* FUnrealMCPCommonUtils::CreateSelfReferenceNode(UEdGraph* Graph, const FVector2D& Position)
{
    if (!Graph)
    {
        return nullptr;
    }
    
    UK2Node_Self* SelfNode = NewObject<UK2Node_Self>(Graph);
    SelfNode->NodePosX = Position.X;
    SelfNode->NodePosY = Position.Y;
    Graph->AddNode(SelfNode, true);
    SelfNode->CreateNewGuid();
    SelfNode->PostPlacedNewNode();
    SelfNode->AllocateDefaultPins();
    
    return SelfNode;
}

UK2Node_IfThenElse* FUnrealMCPCommonUtils::CreateBranchNode(UEdGraph* Graph, const FVector2D& Position)
{
    if (!Graph)
    {
        return nullptr;
    }

    UK2Node_IfThenElse* BranchNode = NewObject<UK2Node_IfThenElse>(Graph);
    BranchNode->NodePosX = Position.X;
    BranchNode->NodePosY = Position.Y;
    Graph->AddNode(BranchNode, true);
    BranchNode->CreateNewGuid();
    BranchNode->PostPlacedNewNode();
    BranchNode->AllocateDefaultPins();

    return BranchNode;
}

UK2Node_ExecutionSequence* FUnrealMCPCommonUtils::CreateSequenceNode(UEdGraph* Graph, const FVector2D& Position, int32 NumOutputs)
{
    if (!Graph)
    {
        return nullptr;
    }

    UK2Node_ExecutionSequence* SequenceNode = NewObject<UK2Node_ExecutionSequence>(Graph);
    SequenceNode->NodePosX = Position.X;
    SequenceNode->NodePosY = Position.Y;
    Graph->AddNode(SequenceNode, true);
    SequenceNode->CreateNewGuid();
    SequenceNode->PostPlacedNewNode();
    SequenceNode->AllocateDefaultPins();

    // AllocateDefaultPins already creates then_0 and then_1; add any extra pins requested.
    const int32 ExtraPinsNeeded = FMath::Max(0, NumOutputs - 2);
    for (int32 i = 0; i < ExtraPinsNeeded; ++i)
    {
        SequenceNode->AddInputPin();
    }

    return SequenceNode;
}

bool FUnrealMCPCommonUtils::ConnectGraphNodes(UEdGraph* Graph, UEdGraphNode* SourceNode, const FString& SourcePinName,
                                           UEdGraphNode* TargetNode, const FString& TargetPinName)
{
    if (!Graph || !SourceNode || !TargetNode)
    {
        return false;
    }
    
    UEdGraphPin* SourcePin = FindPin(SourceNode, SourcePinName, EGPD_Output);
    UEdGraphPin* TargetPin = FindPin(TargetNode, TargetPinName, EGPD_Input);

    if (SourcePin && TargetPin)
    {
        // Go through the schema (the same path the editor uses when you drag a wire) instead of a
        // raw Pin->MakeLinkTo. Wildcard/CustomThunk nodes (Map_Find, Map_Values, Array_Add, etc.)
        // rely on the PinConnectionListChanged notification the schema fires after linking to
        // actually resolve their wildcard pin types - a raw MakeLinkTo leaves them unresolved and
        // the Blueprint fails to compile with "type could not be determined" errors.
        const UEdGraphSchema* Schema = Graph->GetSchema();
        bool bConnected = false;
        if (Schema)
        {
            bConnected = Schema->TryCreateConnection(SourcePin, TargetPin);
        }
        else
        {
            SourcePin->MakeLinkTo(TargetPin);
            bConnected = true;
        }

        if (bConnected)
        {
            // PinConnectionListChanged alone doesn't reliably make wildcard/CustomThunk nodes
            // (Array_Add, Map_Find, etc.) re-derive their wildcard pin types from the pins they're
            // now linked to. Reconstructing both endpoints after linking forces that re-derivation
            // while preserving the links just made, matching what happens when a wire is dragged
            // and dropped in the graph editor.
            if (UK2Node* SourceK2Node = Cast<UK2Node>(SourceNode))
            {
                SourceK2Node->ReconstructNode();
            }
            if (UK2Node* TargetK2Node = Cast<UK2Node>(TargetNode))
            {
                TargetK2Node->ReconstructNode();
            }
        }

        return bConnected;
    }

    return false;
}

UEdGraphPin* FUnrealMCPCommonUtils::FindPin(UEdGraphNode* Node, const FString& PinName, EEdGraphPinDirection Direction)
{
    if (!Node)
    {
        return nullptr;
    }
    
    // Log all pins for debugging
    UE_LOG(LogTemp, Display, TEXT("FindPin: Looking for pin '%s' (Direction: %d) in node '%s'"), 
           *PinName, (int32)Direction, *Node->GetName());
    
    for (UEdGraphPin* Pin : Node->Pins)
    {
        UE_LOG(LogTemp, Display, TEXT("  - Available pin: '%s', Direction: %d, Category: %s"), 
               *Pin->PinName.ToString(), (int32)Pin->Direction, *Pin->PinType.PinCategory.ToString());
    }
    
    // First try exact match
    for (UEdGraphPin* Pin : Node->Pins)
    {
        if (Pin->PinName.ToString() == PinName && (Direction == EGPD_MAX || Pin->Direction == Direction))
        {
            UE_LOG(LogTemp, Display, TEXT("  - Found exact matching pin: '%s'"), *Pin->PinName.ToString());
            return Pin;
        }
    }
    
    // If no exact match and we're looking for a component reference, try case-insensitive match
    for (UEdGraphPin* Pin : Node->Pins)
    {
        if (Pin->PinName.ToString().Equals(PinName, ESearchCase::IgnoreCase) && 
            (Direction == EGPD_MAX || Pin->Direction == Direction))
        {
            UE_LOG(LogTemp, Display, TEXT("  - Found case-insensitive matching pin: '%s'"), *Pin->PinName.ToString());
            return Pin;
        }
    }
    
    // If we're looking for a component output and didn't find it by name, try to find the first data output pin
    if (Direction == EGPD_Output && Cast<UK2Node_VariableGet>(Node) != nullptr)
    {
        for (UEdGraphPin* Pin : Node->Pins)
        {
            if (Pin->Direction == EGPD_Output && Pin->PinType.PinCategory != UEdGraphSchema_K2::PC_Exec)
            {
                UE_LOG(LogTemp, Display, TEXT("  - Found fallback data output pin: '%s'"), *Pin->PinName.ToString());
                return Pin;
            }
        }
    }
    
    UE_LOG(LogTemp, Warning, TEXT("  - No matching pin found for '%s'"), *PinName);
    return nullptr;
}

// Actor utilities
TSharedPtr<FJsonValue> FUnrealMCPCommonUtils::ActorToJson(AActor* Actor)
{
    if (!Actor)
    {
        return MakeShared<FJsonValueNull>();
    }

    // Name, class and transform only. This is what the level-wide listings use, and
    // running them detailed would make the response unusable.
    return MakeShared<FJsonValueObject>(ActorToJsonObject(Actor, false));
}

TSharedPtr<FJsonObject> FUnrealMCPCommonUtils::ActorToJsonObject(AActor* Actor, bool bDetailed)
{
    if (!Actor)
    {
        return nullptr;
    }
    
    TSharedPtr<FJsonObject> ActorObject = MakeShared<FJsonObject>();
    ActorObject->SetStringField(TEXT("name"), Actor->GetName());
    ActorObject->SetStringField(TEXT("class"), Actor->GetClass()->GetName());
    
    FVector Location = Actor->GetActorLocation();
    TArray<TSharedPtr<FJsonValue>> LocationArray;
    LocationArray.Add(MakeShared<FJsonValueNumber>(Location.X));
    LocationArray.Add(MakeShared<FJsonValueNumber>(Location.Y));
    LocationArray.Add(MakeShared<FJsonValueNumber>(Location.Z));
    ActorObject->SetArrayField(TEXT("location"), LocationArray);
    
    FRotator Rotation = Actor->GetActorRotation();
    TArray<TSharedPtr<FJsonValue>> RotationArray;
    RotationArray.Add(MakeShared<FJsonValueNumber>(Rotation.Pitch));
    RotationArray.Add(MakeShared<FJsonValueNumber>(Rotation.Yaw));
    RotationArray.Add(MakeShared<FJsonValueNumber>(Rotation.Roll));
    ActorObject->SetArrayField(TEXT("rotation"), RotationArray);
    
    FVector Scale = Actor->GetActorScale3D();
    TArray<TSharedPtr<FJsonValue>> ScaleArray;
    ScaleArray.Add(MakeShared<FJsonValueNumber>(Scale.X));
    ScaleArray.Add(MakeShared<FJsonValueNumber>(Scale.Y));
    ScaleArray.Add(MakeShared<FJsonValueNumber>(Scale.Z));
    ActorObject->SetArrayField(TEXT("scale"), ScaleArray);

    // bDetailed used to be accepted and then ignored: every caller got the five fields
    // above, so an actor's own variables - any blueprint variable, AActor::Tags -
    // could not be read back at all, and there was no way to tell which of several
    // identical-looking actors was the one wanted.
    if (bDetailed)
    {
        TSharedPtr<FJsonObject> PropertiesObject = MakeShared<FJsonObject>();

        for (TFieldIterator<FProperty> PropIt(Actor->GetClass()); PropIt; ++PropIt)
        {
            FProperty* Property = *PropIt;
            if (!Property)
            {
                continue;
            }

            // Only what the editor or a blueprint can see. Every reflected property
            // would run to thousands of fields on a typical actor.
            if (!Property->HasAnyPropertyFlags(CPF_BlueprintVisible | CPF_Edit))
            {
                continue;
            }

            // Delegates and event dispatchers export as an empty "()" - noise.
            if (Property->IsA<FMulticastDelegateProperty>() || Property->IsA<FDelegateProperty>())
            {
                continue;
            }

            const void* ValueAddr = Property->ContainerPtrToValuePtr<void>(Actor);

            // Components and other instanced sub-objects carry CPF_PersistentInstance,
            // and the converter serialises those by value: one StaticMeshComponent
            // brings hundreds of fields and its own references with it. Report the
            // reference instead, the way a plain UObject* property is reported.
            if (FObjectProperty* ObjectProperty = CastField<FObjectProperty>(Property))
            {
                if (Property->HasAnyPropertyFlags(CPF_PersistentInstance))
                {
                    UObject* Referenced = ObjectProperty->GetObjectPropertyValue(ValueAddr);
                    PropertiesObject->SetStringField(Property->GetName(),
                        Referenced ? Referenced->GetPathName() : TEXT("None"));
                    continue;
                }
            }

            // The converter handles arrays, structs and enums, so TArray<FName> Tags
            // comes back as a JSON array rather than as an opaque string.
            TSharedPtr<FJsonValue> JsonValue = FJsonObjectConverter::UPropertyToJsonValue(Property, ValueAddr);
            if (JsonValue.IsValid())
            {
                // The key is the internal name, which is what set_actor_property takes.
                PropertiesObject->SetField(Property->GetName(), JsonValue);
            }
        }

        ActorObject->SetObjectField(TEXT("properties"), PropertiesObject);
    }

    return ActorObject;
}

UK2Node_Event* FUnrealMCPCommonUtils::FindExistingEventNode(UEdGraph* Graph, const FString& EventName)
{
    if (!Graph)
    {
        return nullptr;
    }

    // Look for existing event nodes
    for (UEdGraphNode* Node : Graph->Nodes)
    {
        UK2Node_Event* EventNode = Cast<UK2Node_Event>(Node);
        if (EventNode && EventNode->EventReference.GetMemberName() == FName(*EventName))
        {
            UE_LOG(LogTemp, Display, TEXT("Found existing event node with name: %s"), *EventName);
            return EventNode;
        }
    }

    return nullptr;
}

namespace
{
    /**
     * Writes one JSON value into one property slot.
     *
     * PropertyAddr points at the property's own storage: the address inside the owning
     * object for a plain property, or the address of a single element inside a TArray.
     * Taking the address as a parameter is what lets the FArrayProperty branch reuse
     * every scalar case below for its elements instead of duplicating them.
     */
    bool SetPropertyValueFromJson(FProperty* Property, void* PropertyAddr,
                                  const TSharedPtr<FJsonValue>& Value,
                                  const FString& PropertyName, FString& OutErrorMessage)
    {
        if (!Property || !PropertyAddr || !Value.IsValid())
        {
            OutErrorMessage = FString::Printf(TEXT("Invalid value for property %s"), *PropertyName);
            return false;
        }

        // Handle different property types
        if (Property->IsA<FBoolProperty>())
        {
            ((FBoolProperty*)Property)->SetPropertyValue(PropertyAddr, Value->AsBool());
            return true;
        }
        else if (Property->IsA<FIntProperty>())
        {
            int32 IntValue = static_cast<int32>(Value->AsNumber());
            FIntProperty* IntProperty = CastField<FIntProperty>(Property);
            if (IntProperty)
            {
                IntProperty->SetPropertyValue(PropertyAddr, IntValue);
                return true;
            }
        }
        else if (Property->IsA<FFloatProperty>())
        {
            ((FFloatProperty*)Property)->SetPropertyValue(PropertyAddr, Value->AsNumber());
            return true;
        }
        else if (Property->IsA<FDoubleProperty>())
        {
            // UE5 stores blueprint "float" values, and FVector components, as doubles.
            // Without this branch those properties fall through to "unsupported type".
            ((FDoubleProperty*)Property)->SetPropertyValue(PropertyAddr, Value->AsNumber());
            return true;
        }
        else if (Property->IsA<FStrProperty>())
        {
            ((FStrProperty*)Property)->SetPropertyValue(PropertyAddr, Value->AsString());
            return true;
        }
        else if (Property->IsA<FByteProperty>())
        {
            FByteProperty* ByteProp = CastField<FByteProperty>(Property);
            UEnum* EnumDef = ByteProp ? ByteProp->GetIntPropertyEnum() : nullptr;
        
            // If this is a TEnumAsByte property (has associated enum)
            if (EnumDef)
            {
                // Handle numeric value
                if (Value->Type == EJson::Number)
                {
                    uint8 ByteValue = static_cast<uint8>(Value->AsNumber());
                    ByteProp->SetPropertyValue(PropertyAddr, ByteValue);
                
                    UE_LOG(LogTemp, Display, TEXT("Setting enum property %s to numeric value: %d"), 
                          *PropertyName, ByteValue);
                    return true;
                }
                // Handle string enum value
                else if (Value->Type == EJson::String)
                {
                    FString EnumValueName = Value->AsString();
                
                    // Try to convert numeric string to number first
                    if (EnumValueName.IsNumeric())
                    {
                        uint8 ByteValue = FCString::Atoi(*EnumValueName);
                        ByteProp->SetPropertyValue(PropertyAddr, ByteValue);
                    
                        UE_LOG(LogTemp, Display, TEXT("Setting enum property %s to numeric string value: %s -> %d"), 
                              *PropertyName, *EnumValueName, ByteValue);
                        return true;
                    }
                
                    // Handle qualified enum names (e.g., "Player0" or "EAutoReceiveInput::Player0")
                    if (EnumValueName.Contains(TEXT("::")))
                    {
                        EnumValueName.Split(TEXT("::"), nullptr, &EnumValueName);
                    }
                
                    int64 EnumValue = EnumDef->GetValueByNameString(EnumValueName);
                    if (EnumValue == INDEX_NONE)
                    {
                        // Try with full name as fallback
                        EnumValue = EnumDef->GetValueByNameString(Value->AsString());
                    }
                
                    if (EnumValue != INDEX_NONE)
                    {
                        ByteProp->SetPropertyValue(PropertyAddr, static_cast<uint8>(EnumValue));
                    
                        UE_LOG(LogTemp, Display, TEXT("Setting enum property %s to name value: %s -> %lld"), 
                              *PropertyName, *EnumValueName, EnumValue);
                        return true;
                    }
                    else
                    {
                        // Log all possible enum values for debugging
                        UE_LOG(LogTemp, Warning, TEXT("Could not find enum value for '%s'. Available options:"), *EnumValueName);
                        for (int32 i = 0; i < EnumDef->NumEnums(); i++)
                        {
                            UE_LOG(LogTemp, Warning, TEXT("  - %s (value: %d)"), 
                                   *EnumDef->GetNameStringByIndex(i), EnumDef->GetValueByIndex(i));
                        }
                    
                        OutErrorMessage = FString::Printf(TEXT("Could not find enum value for '%s'"), *EnumValueName);
                        return false;
                    }
                }
            }
            else
            {
                // Regular byte property
                uint8 ByteValue = static_cast<uint8>(Value->AsNumber());
                ByteProp->SetPropertyValue(PropertyAddr, ByteValue);
                return true;
            }
        }
        else if (Property->IsA<FEnumProperty>())
        {
            FEnumProperty* EnumProp = CastField<FEnumProperty>(Property);
            UEnum* EnumDef = EnumProp ? EnumProp->GetEnum() : nullptr;
            FNumericProperty* UnderlyingNumericProp = EnumProp ? EnumProp->GetUnderlyingProperty() : nullptr;
        
            if (EnumDef && UnderlyingNumericProp)
            {
                // Handle numeric value
                if (Value->Type == EJson::Number)
                {
                    int64 EnumValue = static_cast<int64>(Value->AsNumber());
                    UnderlyingNumericProp->SetIntPropertyValue(PropertyAddr, EnumValue);
                
                    UE_LOG(LogTemp, Display, TEXT("Setting enum property %s to numeric value: %lld"), 
                          *PropertyName, EnumValue);
                    return true;
                }
                // Handle string enum value
                else if (Value->Type == EJson::String)
                {
                    FString EnumValueName = Value->AsString();
                
                    // Try to convert numeric string to number first
                    if (EnumValueName.IsNumeric())
                    {
                        int64 EnumValue = FCString::Atoi64(*EnumValueName);
                        UnderlyingNumericProp->SetIntPropertyValue(PropertyAddr, EnumValue);
                    
                        UE_LOG(LogTemp, Display, TEXT("Setting enum property %s to numeric string value: %s -> %lld"), 
                              *PropertyName, *EnumValueName, EnumValue);
                        return true;
                    }
                
                    // Handle qualified enum names
                    if (EnumValueName.Contains(TEXT("::")))
                    {
                        EnumValueName.Split(TEXT("::"), nullptr, &EnumValueName);
                    }
                
                    int64 EnumValue = EnumDef->GetValueByNameString(EnumValueName);
                    if (EnumValue == INDEX_NONE)
                    {
                        // Try with full name as fallback
                        EnumValue = EnumDef->GetValueByNameString(Value->AsString());
                    }
                
                    if (EnumValue != INDEX_NONE)
                    {
                        UnderlyingNumericProp->SetIntPropertyValue(PropertyAddr, EnumValue);
                    
                        UE_LOG(LogTemp, Display, TEXT("Setting enum property %s to name value: %s -> %lld"), 
                              *PropertyName, *EnumValueName, EnumValue);
                        return true;
                    }
                    else
                    {
                        // Log all possible enum values for debugging
                        UE_LOG(LogTemp, Warning, TEXT("Could not find enum value for '%s'. Available options:"), *EnumValueName);
                        for (int32 i = 0; i < EnumDef->NumEnums(); i++)
                        {
                            UE_LOG(LogTemp, Warning, TEXT("  - %s (value: %d)"), 
                                   *EnumDef->GetNameStringByIndex(i), EnumDef->GetValueByIndex(i));
                        }
                    
                        OutErrorMessage = FString::Printf(TEXT("Could not find enum value for '%s'"), *EnumValueName);
                        return false;
                    }
                }
            }
        }
        else if (Property->IsA<FNameProperty>())
        {
            ((FNameProperty*)Property)->SetPropertyValue(PropertyAddr, FName(*Value->AsString()));
            return true;
        }
        else if (Property->IsA<FStructProperty>())
        {
            FStructProperty* StructProperty = CastField<FStructProperty>(Property);
            UScriptStruct* Struct = StructProperty->Struct;

            // Accept either a JSON array [x,y,z,w] or an object {"r":..,"g":..,"b":..,"a":..}/{"x":..,"y":..,"z":..}
            auto GetComponent = [&Value](int32 Index, const TCHAR* ObjectKeyA, const TCHAR* ObjectKeyB, double Default) -> double
            {
                const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
                if (Value->TryGetArray(Arr) && Arr->IsValidIndex(Index))
                {
                    return (*Arr)[Index]->AsNumber();
                }
                const TSharedPtr<FJsonObject>* Obj = nullptr;
                if (Value->TryGetObject(Obj))
                {
                    double Out = Default;
                    if (ObjectKeyA && (*Obj)->TryGetNumberField(ObjectKeyA, Out)) return Out;
                    if (ObjectKeyB && (*Obj)->TryGetNumberField(ObjectKeyB, Out)) return Out;
                }
                return Default;
            };

            if (Struct == TBaseStructure<FLinearColor>::Get())
            {
                FLinearColor ColorValue(
                    GetComponent(0, TEXT("r"), TEXT("R"), 0.0),
                    GetComponent(1, TEXT("g"), TEXT("G"), 0.0),
                    GetComponent(2, TEXT("b"), TEXT("B"), 0.0),
                    GetComponent(3, TEXT("a"), TEXT("A"), 1.0));
                StructProperty->CopySingleValue(PropertyAddr, &ColorValue);
                return true;
            }
            else if (Struct == TBaseStructure<FVector2D>::Get())
            {
                FVector2D VecValue(
                    GetComponent(0, TEXT("x"), TEXT("X"), 0.0),
                    GetComponent(1, TEXT("y"), TEXT("Y"), 0.0));
                StructProperty->CopySingleValue(PropertyAddr, &VecValue);
                return true;
            }
            else if (Struct == TBaseStructure<FVector>::Get())
            {
                FVector VecValue(
                    GetComponent(0, TEXT("x"), TEXT("X"), 0.0),
                    GetComponent(1, TEXT("y"), TEXT("Y"), 0.0),
                    GetComponent(2, TEXT("z"), TEXT("Z"), 0.0));
                StructProperty->CopySingleValue(PropertyAddr, &VecValue);
                return true;
            }

            OutErrorMessage = FString::Printf(TEXT("Unsupported struct type: %s for property %s"),
                                            *Struct->GetName(), *PropertyName);
            return false;
        }
        else if (FArrayProperty* ArrayProperty = CastField<FArrayProperty>(Property))
        {
            const TArray<TSharedPtr<FJsonValue>>* JsonArray = nullptr;
            if (!Value->TryGetArray(JsonArray) || !JsonArray)
            {
                OutErrorMessage = FString::Printf(TEXT("Property %s is an array - pass a JSON array"), *PropertyName);
                return false;
            }

            FProperty* InnerProperty = ArrayProperty->Inner;
            if (!InnerProperty)
            {
                OutErrorMessage = FString::Printf(TEXT("Array property %s has no element type"), *PropertyName);
                return false;
            }

            // Size the array to the incoming list, then run each element through the same
            // scalar branches above. That is what makes TArray<FName> (an actor's Tags),
            // TArray<FString>, TArray<int32> and TArray<float> work without special cases.
            FScriptArrayHelper ArrayHelper(ArrayProperty, PropertyAddr);
            ArrayHelper.Resize(JsonArray->Num());

            for (int32 Index = 0; Index < JsonArray->Num(); ++Index)
            {
                const FString ElementName = FString::Printf(TEXT("%s[%d]"), *PropertyName, Index);
                if (!SetPropertyValueFromJson(InnerProperty, ArrayHelper.GetRawPtr(Index),
                                              (*JsonArray)[Index], ElementName, OutErrorMessage))
                {
                    // The recursive call already names the element type it could not handle.
                    // Say that the array was left half-written, so the caller re-sends the
                    // whole list rather than assuming nothing happened.
                    OutErrorMessage = FString::Printf(
                        TEXT("%s. Array %s was resized to %d and elements before index %d were written."),
                        *OutErrorMessage, *PropertyName, JsonArray->Num(), Index);
                    return false;
                }
            }

            return true;
        }
        else if (Property->IsA<FObjectProperty>() || Property->IsA<FSoftObjectProperty>())
        {
            FString AssetPath = Value->AsString();
            UObject* Asset = UEditorAssetLibrary::LoadAsset(AssetPath);
            if (!Asset)
            {
                OutErrorMessage = FString::Printf(TEXT("Could not load asset '%s' for property %s"), *AssetPath, *PropertyName);
                return false;
            }

            if (FObjectProperty* ObjectProperty = CastField<FObjectProperty>(Property))
            {
                ObjectProperty->SetObjectPropertyValue(PropertyAddr, Asset);
                return true;
            }
            if (FSoftObjectProperty* SoftObjectProperty = CastField<FSoftObjectProperty>(Property))
            {
                SoftObjectProperty->SetObjectPropertyValue(PropertyAddr, Asset);
                return true;
            }
        }

        OutErrorMessage = FString::Printf(TEXT("Unsupported property type: %s for property %s"),
                                        *Property->GetClass()->GetName(), *PropertyName);
        return false;
    }
}

bool FUnrealMCPCommonUtils::SetObjectProperty(UObject* Object, const FString& PropertyName, 
                                     const TSharedPtr<FJsonValue>& Value, FString& OutErrorMessage)
{
    if (!Object)
    {
        OutErrorMessage = TEXT("Invalid object");
        return false;
    }

    FProperty* Property = Object->GetClass()->FindPropertyByName(*PropertyName);
    if (!Property)
    {
        OutErrorMessage = FString::Printf(TEXT("Property not found: %s"), *PropertyName);
        return false;
    }

    return SetPropertyValueFromJson(Property, Property->ContainerPtrToValuePtr<void>(Object),
                                    Value, PropertyName, OutErrorMessage);
}
// ---------------------------------------------------------------------------
// Pin-type utilities (added 2026-12-06)
// ---------------------------------------------------------------------------

UObject* FUnrealMCPCommonUtils::FindAssetByNameOrPath(const FString& NameOrPath, UClass* ExpectedClass)
{
    if (NameOrPath.IsEmpty())
    {
        return nullptr;
    }

    // 1) Treat it as a full object path first (works for /Script/... and /Game/...).
    if (NameOrPath.Contains(TEXT("/")) || NameOrPath.Contains(TEXT(".")))
    {
        if (UObject* Direct = StaticLoadObject(ExpectedClass ? ExpectedClass : UObject::StaticClass(), nullptr, *NameOrPath))
        {
            return Direct;
        }

        // "/Game/Path/Foo" -> "/Game/Path/Foo.Foo"
        if (!NameOrPath.Contains(TEXT(".")))
        {
            FString AssetName;
            NameOrPath.Split(TEXT("/"), nullptr, &AssetName, ESearchCase::IgnoreCase, ESearchDir::FromEnd);
            if (!AssetName.IsEmpty())
            {
                const FString FullPath = FString::Printf(TEXT("%s.%s"), *NameOrPath, *AssetName);
                if (UObject* Loaded = StaticLoadObject(ExpectedClass ? ExpectedClass : UObject::StaticClass(), nullptr, *FullPath))
                {
                    return Loaded;
                }
            }
        }
    }

    // 2) Fall back to an asset-registry search by bare asset name.
    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
    TArray<FAssetData> AssetDataList;
    AssetRegistryModule.Get().GetAllAssets(AssetDataList);

    for (const FAssetData& AssetData : AssetDataList)
    {
        if (AssetData.AssetName.ToString() == NameOrPath)
        {
            UObject* Asset = AssetData.GetAsset();
            if (Asset && (!ExpectedClass || Asset->IsA(ExpectedClass)))
            {
                return Asset;
            }
        }
    }

    return nullptr;
}

namespace
{
    // Resolves everything except the container (array/set/map) wrapper.
    bool ResolveBasePinType(const FString& RawType, FEdGraphPinType& OutPinType, FString& OutError)
    {
        OutPinType = FEdGraphPinType();

        FString Type = RawType.TrimStartAndEnd();
        if (Type.IsEmpty())
        {
            OutError = TEXT("Empty type string");
            return false;
        }

        // Prefixed, asset-backed forms: Struct:S_Foo, Object:/Script/Engine.StaticMesh, ...
        FString Prefix;
        FString Payload;
        if (Type.Split(TEXT(":"), &Prefix, &Payload))
        {
            Prefix = Prefix.TrimStartAndEnd();
            Payload = Payload.TrimStartAndEnd();

            if (Prefix.Equals(TEXT("Struct"), ESearchCase::IgnoreCase))
            {
                UObject* Found = FUnrealMCPCommonUtils::FindAssetByNameOrPath(Payload, UScriptStruct::StaticClass());
                UScriptStruct* AsStruct = Cast<UScriptStruct>(Found);
                if (!AsStruct)
                {
                    OutError = FString::Printf(TEXT("Struct not found: %s"), *Payload);
                    return false;
                }
                OutPinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
                OutPinType.PinSubCategoryObject = AsStruct;
                return true;
            }

            if (Prefix.Equals(TEXT("Enum"), ESearchCase::IgnoreCase))
            {
                UObject* Found = FUnrealMCPCommonUtils::FindAssetByNameOrPath(Payload, UEnum::StaticClass());
                UEnum* AsEnum = Cast<UEnum>(Found);
                if (!AsEnum)
                {
                    OutError = FString::Printf(TEXT("Enum not found: %s"), *Payload);
                    return false;
                }
                OutPinType.PinCategory = UEdGraphSchema_K2::PC_Byte;
                OutPinType.PinSubCategoryObject = AsEnum;
                return true;
            }

            const bool bObject     = Prefix.Equals(TEXT("Object"), ESearchCase::IgnoreCase);
            const bool bClass      = Prefix.Equals(TEXT("Class"), ESearchCase::IgnoreCase);
            const bool bSoftObject = Prefix.Equals(TEXT("SoftObject"), ESearchCase::IgnoreCase);
            const bool bSoftClass  = Prefix.Equals(TEXT("SoftClass"), ESearchCase::IgnoreCase);
            const bool bInterface  = Prefix.Equals(TEXT("Interface"), ESearchCase::IgnoreCase);

            if (bObject || bClass || bSoftObject || bSoftClass || bInterface)
            {
                // Direct class path, e.g. /Script/Engine.StaticMesh
                UClass* ResolvedClass = LoadClass<UObject>(nullptr, *Payload);

                if (!ResolvedClass)
                {
                    // A Blueprint asset: use its generated class.
                    UObject* Found = FUnrealMCPCommonUtils::FindAssetByNameOrPath(Payload, nullptr);
                    if (UBlueprint* AsBlueprint = Cast<UBlueprint>(Found))
                    {
                        ResolvedClass = AsBlueprint->GeneratedClass;
                    }
                    else if (UClass* AsClass = Cast<UClass>(Found))
                    {
                        ResolvedClass = AsClass;
                    }
                }

                if (!ResolvedClass)
                {
                    OutError = FString::Printf(TEXT("Class not found: %s"), *Payload);
                    return false;
                }

                if (bObject)          { OutPinType.PinCategory = UEdGraphSchema_K2::PC_Object; }
                else if (bClass)      { OutPinType.PinCategory = UEdGraphSchema_K2::PC_Class; }
                else if (bSoftObject) { OutPinType.PinCategory = UEdGraphSchema_K2::PC_SoftObject; }
                else if (bSoftClass)  { OutPinType.PinCategory = UEdGraphSchema_K2::PC_SoftClass; }
                else                  { OutPinType.PinCategory = UEdGraphSchema_K2::PC_Interface; }

                OutPinType.PinSubCategoryObject = ResolvedClass;
                return true;
            }

            OutError = FString::Printf(TEXT("Unknown type prefix: %s"), *Prefix);
            return false;
        }

        // Plain primitive / built-in struct names.
        if (Type.Equals(TEXT("Boolean"), ESearchCase::IgnoreCase) || Type.Equals(TEXT("Bool"), ESearchCase::IgnoreCase))
        {
            OutPinType.PinCategory = UEdGraphSchema_K2::PC_Boolean;
            return true;
        }
        if (Type.Equals(TEXT("Byte"), ESearchCase::IgnoreCase))
        {
            OutPinType.PinCategory = UEdGraphSchema_K2::PC_Byte;
            return true;
        }
        if (Type.Equals(TEXT("Integer"), ESearchCase::IgnoreCase) || Type.Equals(TEXT("Int"), ESearchCase::IgnoreCase))
        {
            OutPinType.PinCategory = UEdGraphSchema_K2::PC_Int;
            return true;
        }
        if (Type.Equals(TEXT("Integer64"), ESearchCase::IgnoreCase) || Type.Equals(TEXT("Int64"), ESearchCase::IgnoreCase))
        {
            OutPinType.PinCategory = UEdGraphSchema_K2::PC_Int64;
            return true;
        }
        // UE5: Blueprint "Float" is a real number. PC_Float alone is legacy and silently
        // degrades - that is what made every Float request come out as an Integer.
        if (Type.Equals(TEXT("Float"), ESearchCase::IgnoreCase) || Type.Equals(TEXT("Double"), ESearchCase::IgnoreCase) || Type.Equals(TEXT("Real"), ESearchCase::IgnoreCase))
        {
            OutPinType.PinCategory = UEdGraphSchema_K2::PC_Real;
            OutPinType.PinSubCategory = UEdGraphSchema_K2::PC_Double;
            return true;
        }
        if (Type.Equals(TEXT("String"), ESearchCase::IgnoreCase))
        {
            OutPinType.PinCategory = UEdGraphSchema_K2::PC_String;
            return true;
        }
        if (Type.Equals(TEXT("Name"), ESearchCase::IgnoreCase))
        {
            OutPinType.PinCategory = UEdGraphSchema_K2::PC_Name;
            return true;
        }
        if (Type.Equals(TEXT("Text"), ESearchCase::IgnoreCase))
        {
            OutPinType.PinCategory = UEdGraphSchema_K2::PC_Text;
            return true;
        }

        struct FBuiltinStructEntry
        {
            const TCHAR* Name;
            UScriptStruct* Struct;
        };
        const FBuiltinStructEntry Builtins[] = {
            { TEXT("Vector"),      TBaseStructure<FVector>::Get() },
            { TEXT("Vector2D"),    TBaseStructure<FVector2D>::Get() },
            { TEXT("Rotator"),     TBaseStructure<FRotator>::Get() },
            { TEXT("Transform"),   TBaseStructure<FTransform>::Get() },
            { TEXT("LinearColor"), TBaseStructure<FLinearColor>::Get() },
            { TEXT("Color"),       TBaseStructure<FColor>::Get() },
        };
        for (const FBuiltinStructEntry& Builtin : Builtins)
        {
            if (Type.Equals(Builtin.Name, ESearchCase::IgnoreCase))
            {
                OutPinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
                OutPinType.PinSubCategoryObject = Builtin.Struct;
                return true;
            }
        }

        // Last resort: an unprefixed name that happens to be a struct asset.
        if (UObject* Found = FUnrealMCPCommonUtils::FindAssetByNameOrPath(Type, UScriptStruct::StaticClass()))
        {
            OutPinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
            OutPinType.PinSubCategoryObject = Cast<UScriptStruct>(Found);
            return true;
        }

        OutError = FString::Printf(TEXT("Unsupported type: %s"), *RawType);
        return false;
    }
}

bool FUnrealMCPCommonUtils::ParsePinType(const FString& TypeString, const FString& ContainerType,
                                         const FString& MapValueType, FEdGraphPinType& OutPinType, FString& OutError)
{
    FString BaseType = TypeString.TrimStartAndEnd();
    FString Container = ContainerType.TrimStartAndEnd();

    // Convenience: "Name[]" means an array of Name.
    if (BaseType.EndsWith(TEXT("[]")))
    {
        BaseType = BaseType.LeftChop(2).TrimStartAndEnd();
        if (Container.IsEmpty() || Container.Equals(TEXT("None"), ESearchCase::IgnoreCase))
        {
            Container = TEXT("Array");
        }
    }

    if (!ResolveBasePinType(BaseType, OutPinType, OutError))
    {
        return false;
    }

    if (Container.IsEmpty() || Container.Equals(TEXT("None"), ESearchCase::IgnoreCase) || Container.Equals(TEXT("Single"), ESearchCase::IgnoreCase))
    {
        OutPinType.ContainerType = EPinContainerType::None;
        return true;
    }
    if (Container.Equals(TEXT("Array"), ESearchCase::IgnoreCase))
    {
        OutPinType.ContainerType = EPinContainerType::Array;
        return true;
    }
    if (Container.Equals(TEXT("Set"), ESearchCase::IgnoreCase))
    {
        OutPinType.ContainerType = EPinContainerType::Set;
        return true;
    }
    if (Container.Equals(TEXT("Map"), ESearchCase::IgnoreCase))
    {
        FEdGraphPinType ValuePinType;
        if (!ResolveBasePinType(MapValueType, ValuePinType, OutError))
        {
            OutError = FString::Printf(TEXT("Map value type invalid: %s"), *OutError);
            return false;
        }
        OutPinType.ContainerType = EPinContainerType::Map;
        OutPinType.PinValueType = FEdGraphTerminalType::FromPinType(ValuePinType);
        return true;
    }

    OutError = FString::Printf(TEXT("Unknown container type: %s"), *ContainerType);
    return false;
}
