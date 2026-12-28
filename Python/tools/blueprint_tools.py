"""
Blueprint Tools for Unreal MCP.

This module provides tools for creating and manipulating Blueprint assets in Unreal Engine.
"""

import logging
from typing import Dict, List, Any
from mcp.server.fastmcp import FastMCP, Context

# Get logger
logger = logging.getLogger("UnrealMCP")

def register_blueprint_tools(mcp: FastMCP):
    """Register Blueprint tools with the MCP server."""
    
    @mcp.tool()
    def create_blueprint(
        ctx: Context,
        name: str,
        parent_class: str
    ) -> Dict[str, Any]:
        """Create a new Blueprint class."""
        # Import inside function to avoid circular imports
        from unreal_mcp_server import get_unreal_connection
        
        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
                
            response = unreal.send_command("create_blueprint", {
                "name": name,
                "parent_class": parent_class
            })
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Blueprint creation response: {response}")
            return response or {}
            
        except Exception as e:
            error_msg = f"Error creating blueprint: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def add_component_to_blueprint(
        ctx: Context,
        blueprint_name: str,
        component_type: str,
        component_name: str,
        location: List[float] = [],
        rotation: List[float] = [],
        scale: List[float] = [],
        component_properties: Dict[str, Any] = {}
    ) -> Dict[str, Any]:
        """
        Add a component to a Blueprint.
        
        Args:
            blueprint_name: Name of the target Blueprint
            component_type: Type of component to add (use component class name without U prefix)
            component_name: Name for the new component
            location: [X, Y, Z] coordinates for component's position
            rotation: [Pitch, Yaw, Roll] values for component's rotation
            scale: [X, Y, Z] values for component's scale
            component_properties: Additional properties to set on the component
        
        Returns:
            Information about the added component
        """
        from unreal_mcp_server import get_unreal_connection
        
        try:
            # Ensure all parameters are properly formatted
            params = {
                "blueprint_name": blueprint_name,
                "component_type": component_type,
                "component_name": component_name,
                "location": location or [0.0, 0.0, 0.0],
                "rotation": rotation or [0.0, 0.0, 0.0],
                "scale": scale or [1.0, 1.0, 1.0]
            }
            
            # Add component_properties if provided
            if component_properties and len(component_properties) > 0:
                params["component_properties"] = component_properties
            
            # Validate location, rotation, and scale formats
            for param_name in ["location", "rotation", "scale"]:
                param_value = params[param_name]
                if not isinstance(param_value, list) or len(param_value) != 3:
                    logger.error(f"Invalid {param_name} format: {param_value}. Must be a list of 3 float values.")
                    return {"success": False, "message": f"Invalid {param_name} format. Must be a list of 3 float values."}
                # Ensure all values are float
                params[param_name] = [float(val) for val in param_value]
            
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
                
            logger.info(f"Adding component to blueprint with params: {params}")
            response = unreal.send_command("add_component_to_blueprint", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Component addition response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error adding component to blueprint: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def set_static_mesh_properties(
        ctx: Context,
        blueprint_name: str,
        component_name: str,
        static_mesh: str = "/Engine/BasicShapes/Cube.Cube"
    ) -> Dict[str, Any]:
        """
        Set static mesh properties on a StaticMeshComponent.
        
        Args:
            blueprint_name: Name of the target Blueprint
            component_name: Name of the StaticMeshComponent
            static_mesh: Path to the static mesh asset (e.g., "/Engine/BasicShapes/Cube.Cube")
            
        Returns:
            Response indicating success or failure
        """
        from unreal_mcp_server import get_unreal_connection
        
        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            params = {
                "blueprint_name": blueprint_name,
                "component_name": component_name,
                "static_mesh": static_mesh
            }
            
            logger.info(f"Setting static mesh properties with params: {params}")
            response = unreal.send_command("set_static_mesh_properties", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Set static mesh properties response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error setting static mesh properties: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def set_component_property(
        ctx: Context,
        blueprint_name: str,
        component_name: str,
        property_name: str,
        property_value,
    ) -> Dict[str, Any]:
        """Set a property on a component in a Blueprint."""
        from unreal_mcp_server import get_unreal_connection
        
        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            params = {
                "blueprint_name": blueprint_name,
                "component_name": component_name,
                "property_name": property_name,
                "property_value": property_value
            }
            
            logger.info(f"Setting component property with params: {params}")
            response = unreal.send_command("set_component_property", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Set component property response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error setting component property: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def set_physics_properties(
        ctx: Context,
        blueprint_name: str,
        component_name: str,
        simulate_physics: bool = True,
        gravity_enabled: bool = True,
        mass: float = 1.0,
        linear_damping: float = 0.01,
        angular_damping: float = 0.0
    ) -> Dict[str, Any]:
        """Set physics properties on a component."""
        from unreal_mcp_server import get_unreal_connection
        
        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            params = {
                "blueprint_name": blueprint_name,
                "component_name": component_name,
                "simulate_physics": simulate_physics,
                "gravity_enabled": gravity_enabled,
                "mass": float(mass),
                "linear_damping": float(linear_damping),
                "angular_damping": float(angular_damping)
            }
            
            logger.info(f"Setting physics properties with params: {params}")
            response = unreal.send_command("set_physics_properties", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Set physics properties response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error setting physics properties: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}
    
    @mcp.tool()
    def compile_blueprint(
        ctx: Context,
        blueprint_name: str
    ) -> Dict[str, Any]:
        """Compile a Blueprint."""
        from unreal_mcp_server import get_unreal_connection
        
        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            params = {
                "blueprint_name": blueprint_name
            }
            
            logger.info(f"Compiling blueprint: {blueprint_name}")
            response = unreal.send_command("compile_blueprint", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Compile blueprint response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error compiling blueprint: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def set_blueprint_property(
        ctx: Context,
        blueprint_name: str,
        property_name: str,
        property_value
    ) -> Dict[str, Any]:
        """
        Set a property on a Blueprint class default object.
        
        Args:
            blueprint_name: Name of the target Blueprint
            property_name: Name of the property to set
            property_value: Value to set the property to
            
        Returns:
            Response indicating success or failure
        """
        from unreal_mcp_server import get_unreal_connection
        
        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            params = {
                "blueprint_name": blueprint_name,
                "property_name": property_name,
                "property_value": property_value
            }
            
            logger.info(f"Setting blueprint property with params: {params}")
            response = unreal.send_command("set_blueprint_property", params)
            
            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}
            
            logger.info(f"Set blueprint property response: {response}")
            return response
            
        except Exception as e:
            error_msg = f"Error setting blueprint property: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    # @mcp.tool() commented out, just use set_component_property instead
    def set_pawn_properties(
        ctx: Context,
        blueprint_name: str,
        auto_possess_player: str = "",
        use_controller_rotation_yaw: bool = None,
        use_controller_rotation_pitch: bool = None,
        use_controller_rotation_roll: bool = None,
        can_be_damaged: bool = None
    ) -> Dict[str, Any]:
        """
        Set common Pawn properties on a Blueprint.
        This is a utility function that sets multiple pawn-related properties at once.
        
        Args:
            blueprint_name: Name of the target Blueprint (must be a Pawn or Character)
            auto_possess_player: Auto possess player setting (None, "Disabled", "Player0", "Player1", etc.)
            use_controller_rotation_yaw: Whether the pawn should use the controller's yaw rotation
            use_controller_rotation_pitch: Whether the pawn should use the controller's pitch rotation
            use_controller_rotation_roll: Whether the pawn should use the controller's roll rotation
            can_be_damaged: Whether the pawn can be damaged
            
        Returns:
            Response indicating success or failure with detailed results for each property
        """
        from unreal_mcp_server import get_unreal_connection
        
        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}
            
            # Define the properties to set
            properties = {}
            if auto_possess_player and auto_possess_player != "":
                properties["auto_possess_player"] = auto_possess_player
            
            # Only include boolean properties if they were explicitly set
            if use_controller_rotation_yaw is not None:
                properties["bUseControllerRotationYaw"] = use_controller_rotation_yaw
            if use_controller_rotation_pitch is not None:
                properties["bUseControllerRotationPitch"] = use_controller_rotation_pitch
            if use_controller_rotation_roll is not None:
                properties["bUseControllerRotationRoll"] = use_controller_rotation_roll
            if can_be_damaged is not None:
                properties["bCanBeDamaged"] = can_be_damaged
                
            if not properties:
                logger.warning("No properties specified to set")
                return {"success": True, "message": "No properties specified to set", "results": {}}
            
            # Set each property using the generic set_blueprint_property function
            results = {}
            overall_success = True
            
            for prop_name, prop_value in properties.items():
                params = {
                    "blueprint_name": blueprint_name,
                    "property_name": prop_name,
                    "property_value": prop_value
                }
                
                logger.info(f"Setting pawn property {prop_name} to {prop_value}")
                response = unreal.send_command("set_blueprint_property", params)
                
                if not response:
                    logger.error(f"No response from Unreal Engine for property {prop_name}")
                    results[prop_name] = {"success": False, "message": "No response from Unreal Engine"}
                    overall_success = False
                    continue
                
                results[prop_name] = response
                if not response.get("success", False):
                    overall_success = False
            
            return {
                "success": overall_success,
                "message": "Pawn properties set" if overall_success else "Some pawn properties failed to set",
                "results": results
            }
            
        except Exception as e:
            error_msg = f"Error setting pawn properties: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def get_data_table_row(
        ctx: Context,
        data_table_path: str,
        row_name: str
    ) -> Dict[str, Any]:
        """Read a single row's current field values from a DataTable asset.

        data_table_path: content path to the DataTable (e.g. "/Game/.../DT_QuestDefinitions").
        row_name: the row's Row Name.

        Field keys in the returned row_data are the struct's real (reflection) property
        names - for a UserDefinedStruct these include the GUID suffix Unreal generates
        internally (e.g. "RequiredCount_26_41A1B65F...").
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            params = {
                "data_table_path": data_table_path,
                "row_name": row_name
            }

            logger.info(f"Getting DataTable row '{row_name}' from {data_table_path}")
            response = unreal.send_command("get_data_table_row", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            return response

        except Exception as e:
            error_msg = f"Error getting DataTable row: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def set_data_table_row(
        ctx: Context,
        data_table_path: str,
        row_name: str,
        row_data: Dict[str, Any]
    ) -> Dict[str, Any]:
        """Patch fields on an existing DataTable row (does not create new rows).

        data_table_path: content path to the DataTable (e.g. "/Game/.../DT_QuestDefinitions").
        row_name: the row's Row Name (must already exist).
        row_data: field-name -> value pairs to set. Only fields you include are touched;
            everything else on the row is left as-is. Use the real (reflection) property
            names as returned by get_data_table_row - for a UserDefinedStruct these
            include the GUID suffix (e.g. "bRequiresTurnIn_19_D33CDCF9...": true). Nested
            struct/array fields are plain JSON objects/arrays of the same shape.
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            params = {
                "data_table_path": data_table_path,
                "row_name": row_name,
                "row_data": row_data
            }

            logger.info(f"Setting DataTable row '{row_name}' on {data_table_path}: {row_data}")
            response = unreal.send_command("set_data_table_row", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            return response

        except Exception as e:
            error_msg = f"Error setting DataTable row: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def add_data_table_row(
        ctx: Context,
        data_table_path: str,
        row_name: str,
        row_data: Dict[str, Any] = None
    ) -> Dict[str, Any]:
        """Create a new row in a DataTable asset.

        data_table_path: content path to the DataTable (e.g. "/Game/Data/DT_Items").
        row_name: Row Name for the new row. Fails if a row by that name already exists -
            use set_data_table_row to change an existing row.
        row_data: field-name -> value pairs for the new row. Optional; any field you
            leave out keeps the struct's own default. Use the real (reflection) property
            names as returned by get_data_table_row - for a UserDefinedStruct these
            include the GUID suffix (e.g. "Damage_3_7A1C9B2E...": 25). Nested
            struct/array fields are plain JSON objects/arrays of the same shape.
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            params = {
                "data_table_path": data_table_path,
                "row_name": row_name
            }
            if row_data is not None:
                params["row_data"] = row_data

            logger.info(f"Adding DataTable row '{row_name}' to {data_table_path}: {row_data}")
            response = unreal.send_command("add_data_table_row", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            if response.get("status") == "error":
                error_msg = response.get("error") or response.get("message", "Unknown Unreal error")
                logger.error(f"Error adding DataTable row: {error_msg}")
                return {"success": False, "message": error_msg}

            # The bridge wraps a handler's payload in "result" - read it from there, not
            # from the top level, or every field comes back empty.
            return response.get("result", response)

        except Exception as e:
            error_msg = f"Error adding DataTable row: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def rename_data_table_row(
        ctx: Context,
        data_table_path: str,
        old_row_name: str,
        new_row_name: str
    ) -> Dict[str, Any]:
        """Change a DataTable row's Row Name, keeping its field values.

        data_table_path: content path to the DataTable (e.g. "/Game/Data/DT_Items").
        old_row_name: the row's current Row Name (must exist).
        new_row_name: the name to give it. Fails if a row by that name already exists.

        The row keeps its place in the table; it does not move to the bottom. Note that
        nothing rewrites references to the old name - Blueprints or assets that look the
        row up by name need updating separately.
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            params = {
                "data_table_path": data_table_path,
                "old_row_name": old_row_name,
                "new_row_name": new_row_name
            }

            logger.info(f"Renaming DataTable row '{old_row_name}' to '{new_row_name}' on {data_table_path}")
            response = unreal.send_command("rename_data_table_row", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            if response.get("status") == "error":
                error_msg = response.get("error") or response.get("message", "Unknown Unreal error")
                logger.error(f"Error renaming DataTable row: {error_msg}")
                return {"success": False, "message": error_msg}

            # The bridge wraps a handler's payload in "result" - read it from there, not
            # from the top level, or every field comes back empty.
            return response.get("result", response)

        except Exception as e:
            error_msg = f"Error renaming DataTable row: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def remove_data_table_row(
        ctx: Context,
        data_table_path: str,
        row_name: str
    ) -> Dict[str, Any]:
        """Delete a row from a DataTable asset.

        data_table_path: content path to the DataTable (e.g. "/Game/Data/DT_Items").
        row_name: the row's Row Name (must exist - a missing row is an error, not a
            silent no-op).

        The deleted row's field values come back as removed_row_data, so the row can be
        put back with add_data_table_row if this was a mistake.
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            params = {
                "data_table_path": data_table_path,
                "row_name": row_name
            }

            logger.info(f"Removing DataTable row '{row_name}' from {data_table_path}")
            response = unreal.send_command("remove_data_table_row", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            if response.get("status") == "error":
                error_msg = response.get("error") or response.get("message", "Unknown Unreal error")
                logger.error(f"Error removing DataTable row: {error_msg}")
                return {"success": False, "message": error_msg}

            # The bridge wraps a handler's payload in "result" - read it from there, not
            # from the top level, or every field comes back empty.
            return response.get("result", response)

        except Exception as e:
            error_msg = f"Error removing DataTable row: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def create_user_defined_struct(
        ctx: Context,
        name: str,
        path: str,
        fields: List[Dict[str, Any]] = None
    ) -> Dict[str, Any]:
        """
        Create a User Defined Struct asset with the given fields.

        Args:
            name: Struct asset name (e.g. "S_PlayerSaveData")
            path: Content folder it goes in (e.g. "/Game/Dev/Data")
            fields: Ordered list of {"name": str, "type": str,
                    "container_type": str (optional), "map_value_type": str (optional),
                    "default_value": str (optional)}

        Type strings accept:
                Primitives: Boolean, Byte, Integer, Integer64, Float, String, Name, Text.
                Built-in structs: Vector, Vector2D, Rotator, Transform, LinearColor, Color.
                Asset-backed, by full path or bare asset name:
                    "Struct:S_PlayerSaveData" / "Struct:/Game/Dev/Data/S_PlayerSaveData"
                    "Enum:E_FlightPhase"
                    "Object:/Script/Engine.StaticMesh" / "Object:BP_MalePlayer"
                    "Class:...", "SoftObject:...", "SoftClass:...", "Interface:..."
                Shorthand "Name[]" equals type "Name" with container_type "Array".

        Note: Unreal appends a GUID to each field's internal property name. The
        friendly names passed here are what show in the editor and in Break/Make
        nodes; get_data_table_row returns the internal names.

        Returns:
            Response with the asset path and the resulting field list
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            params = {
                "name": name,
                "path": path,
                "fields": fields or []
            }

            logger.info(f"Creating user defined struct '{name}' in {path}")
            response = unreal.send_command("create_user_defined_struct", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            return response

        except Exception as e:
            error_msg = f"Error creating user defined struct: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    @mcp.tool()
    def add_struct_variable(
        ctx: Context,
        struct_path: str,
        field_name: str,
        field_type: str,
        container_type: str = None,
        map_value_type: str = None,
        default_value: str = None
    ) -> Dict[str, Any]:
        """
        Append one field to an existing User Defined Struct.

        Adding a field is safe for existing data; renaming, reordering or retyping
        existing fields is not, and this tool deliberately cannot do those.

        Args:
            struct_path: Full path or bare asset name of the struct
            field_name: Name of the new field
            field_type: Same type strings as create_user_defined_struct
            container_type: None/"Array"/"Set"/"Map"
            map_value_type: Value type when container_type is "Map"
            default_value: Literal default value

        Returns:
            Response with the struct's full field list after the addition
        """
        from unreal_mcp_server import get_unreal_connection

        try:
            unreal = get_unreal_connection()
            if not unreal:
                logger.error("Failed to connect to Unreal Engine")
                return {"success": False, "message": "Failed to connect to Unreal Engine"}

            params = {
                "struct_path": struct_path,
                "field_name": field_name,
                "field_type": field_type
            }
            if container_type is not None:
                params["container_type"] = container_type
            if map_value_type is not None:
                params["map_value_type"] = map_value_type
            if default_value is not None:
                params["default_value"] = default_value

            logger.info(f"Adding field '{field_name}' to struct {struct_path}")
            response = unreal.send_command("add_struct_variable", params)

            if not response:
                logger.error("No response from Unreal Engine")
                return {"success": False, "message": "No response from Unreal Engine"}

            return response

        except Exception as e:
            error_msg = f"Error adding struct variable: {e}"
            logger.error(error_msg)
            return {"success": False, "message": error_msg}

    logger.info("Blueprint tools registered successfully")
